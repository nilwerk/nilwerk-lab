"""Plant Buddy "Sprout" case: parametric CadQuery model built around the routed board.

Frame (mm): x = board x, y = -board y (up is +y, head top edge at y 0), z = 0 on the PCB
front (top copper), front of the case toward +z, PCB back at z = -1.6 (the seam plane).

Parts (assembled pose):
  face_body    front shell, colour 1 (sunny yellow)
  face_accent  leaves + grass skirt, colour 2 (leaf green), printed together with face_body
  back         back cover / battery door, colour 3 (terracotta), 2 x ST2.2 screws
  mouth        smile button cap, colour 4 (coral), presses SW1

Every component dimension comes from evidence/EVIDENCE.md or board.json (dump_board.py).
"""
import json
import math
import os

import cadquery as cq
from shapely.geometry import LineString, Point, Polygon, box
from shapely import affinity
from shapely.ops import unary_union

HERE = os.path.dirname(os.path.abspath(__file__))
BOARD = json.load(open(os.path.join(HERE, "board.json")))

# ---- sourced component data (see evidence/EVIDENCE.md) -------------------------------
T_PCB = BOARD["thickness"]          # 1.6, routed board
SW_H, SW_TOL = 2.0, 0.1             # HX 3x4x2 drawing: 2.0 +/-0.1 high, actuator dia 1.8
CLIP_H = 3.75                       # MY-2032-16 drawing MY-CP-0209
CELL_D, CELL_H = 20.0, 3.2          # CR2032 spec: dia 20.0 (+0/-0.3), h 3.2 (+0/-0.3)
SCREW_D, SCREW_HEAD_D, SCREW_HEAD_K, SCREW_L = 2.2, 4.2, 1.6, 6.5  # ISO 7049 ST2.2 x 6.5
SOIL_LINE_Y = -48.6                 # board silk soil line (board y 48.6)

# ---- design parameters ----------------------------------------------------------------
GAP = 0.2            # board edge to inner wall
WALL = 3.0           # side wall: V2 target 3 mm (Arsany 14 Dec; a target, not a hard limit). Was 1.6 in the Drive draft.
TOP_WALL = 2.8       # top wall (holds the back-cover tongue groove)
PLATE = 1.2          # face plate
C_FRONT = 2.9        # PCB front to face-plate inside (SW1 2.0 + cap flange 0.8 + 0.1)
C_BACK = 4.1         # PCB back to back-plate inside (clip 3.75 + 0.35)
BACK_PLATE = 1.2
LEDGE = 0.8          # PCB rests on this band (front side) and is clamped by the back rim
CHAMFER = 0.8        # 45 deg bed-side edge on face and back
BOTTOM_Y = -48.3     # case bottom, 0.3 above the soil line
BOTTOM_WALL = 1.2
CORNER_R = 6.0
TAPER_FROM_Y, BOTTOM_HALF_INSET = -36.0, 2.8   # lower body narrows toward the soil
SCREW_XY = [(5.0, -41.5), (23.0, -41.5)]
FACE_BOSS_D, BACK_BOSS_D, PILOT_D, CLEAR_D, CBORE_D = 5.0, 7.0, 1.8, 2.5, 4.8
SKIN_OVER_PILOT = 0.8
GROOVE_W, GROOVE_H, TONGUE_CLR = 1.0, 2.0, 0.15
EYE_W, EYE_H, EYE_DEPTH = 3.6, 4.4, 0.4      # decorative eye socket around the pupil opening
PUPIL_D = 2.2                                # through opening over each LED (0603 diagonal 1.79)
TUBE_WALL, TUBE_Z0 = 0.8, 0.85               # light tube around the LED; bottom 0.15 above the 0.7 LED envelope
ALS_D_IN, ALS_D_OUT = 3.2, 4.4               # through cone over U2 (inside / front surface)
VENT_W, VENT_Y0, VENT_Y1 = 0.9, -43.3, -46.8 # front "grass blade" vent slots over TH1
VENT_XS = (10.4, 12.2, 14.0, 15.8, 17.6)       # inside the stake ledge band (x 9.8-18.2)
BVENT_XS, BVENT_W, BVENT_Z = (10.9, 14.0, 17.1), 1.8, (0.9, 2.6)  # bottom-wall vents (0.8 web above the stake notch)
MOUTH_W, MOUTH_H, MOUTH_TOP = 8.0, 3.6, -26.0
CAP_CLR, CAP_FLANGE, CAP_FLANGE_T, CAP_PROUD = 0.2, 1.0, 0.8, 0.4
LEAF_L, LEAF_W, LEAF_T = 15.0, 8.0, 2.4
# leaf plug-in (dovetail tab slides -y into a pocket in the top wall; prints back-down, no support)
TAB_CX, TAB_Z0, TAB_Z1 = 14.0, 1.7, 3.15       # tab bottom flush with the leaf back (the bed)
TAB_HW0, TAB_HW1 = 1.7, 1.2                    # half width at the bottom / top of the dovetail
TAB_Y_END, TAB_CLR = 1.5, 0.1                  # tab tip depth (y) and clearance per side
POCKET_END_GAP = 0.1

Z_SEAM = -T_PCB
Z_FACE_IN = C_FRONT
Z_FRONT = C_FRONT + PLATE
Z_BACK_IN = Z_SEAM - C_BACK
Z_BACK = Z_BACK_IN - BACK_PLATE
Z_LEAF_BACK = Z_FRONT - LEAF_T
Z_SCREW_HEAD = Z_FACE_IN - SCREW_L          # head underside; tip lands at the plate inside
assert C_FRONT >= SW_H + SW_TOL + CAP_FLANGE_T - 0.05
assert C_BACK > CLIP_H and CLIP_H > CELL_H

RES = 8


def part_pos(ref):
    p = next(p for p in BOARD["parts"] if p["ref"] == ref)
    return p["x"], -p["y"]


def board_poly():
    return Polygon([(x, -y) for x, y in BOARD["outline"]]).buffer(0)


def rounded(poly, r):
    return poly.buffer(-r, resolution=RES).buffer(r, resolution=RES)


def outer_outline():
    x0, x1 = -GAP - WALL, 28 + GAP + WALL
    top = GAP + TOP_WALL
    pts = [(x0, top), (x1, top), (x1, TAPER_FROM_Y), (x1 - BOTTOM_HALF_INSET, BOTTOM_Y),
           (x0 + BOTTOM_HALF_INSET, BOTTOM_Y), (x0, TAPER_FROM_Y)]
    p = rounded(Polygon(pts), CORNER_R)
    return p.buffer(3, resolution=RES).buffer(-3, resolution=RES)


def leaf(base, angle_deg):
    n = 24
    pts = []
    for i in range(n + 1):
        t = i / n
        pts.append((t * LEAF_L, LEAF_W / 2 * math.sin(math.pi * t) ** 0.75))
    for i in range(n, -1, -1):
        t = i / n
        pts.append((t * LEAF_L, -LEAF_W / 2 * math.sin(math.pi * t) ** 0.75 * 0.8))
    p = Polygon(pts).buffer(0)
    p = affinity.rotate(p, angle_deg, origin=(0, 0))
    return affinity.translate(p, *base)


def leaf_vein(base, angle_deg):
    v = box(3.5, -0.3, LEAF_L * 0.75, 0.3).buffer(0.0)
    v = affinity.translate(affinity.rotate(v, angle_deg, origin=(0, 0)), *base)
    return v.intersection(leaf(base, angle_deg).buffer(-1.2))


def sprout_outline():
    top = GAP + TOP_WALL
    stem = box(12.6, top - 1.0, 15.4, top + 3.0).buffer(0.6, resolution=RES)
    left = leaf((13.0, top + 2.2), 140)
    right = leaf((15.0, top + 2.2), 40)
    return unary_union([stem, left, right]).buffer(0.4, resolution=RES).buffer(-0.4, resolution=RES)


def skirt_region():
    xs = [(-5 + i * 0.25) for i in range(int(43 / 0.25))]
    wave = [(x, -37.4 + 0.9 * math.sin(2 * math.pi * (x - 14) / 7.0 + math.pi / 2)) for x in xs]
    return Polygon(wave + [(xs[-1], -60), (xs[0], -60)]).buffer(0)


def mouth_shape(grow=0.0):
    cx = part_pos("SW1")[0]
    pts = [(cx + MOUTH_W / 2 * math.cos(a), MOUTH_TOP - MOUTH_H * math.sin(a))
           for a in [math.pi * i / 32 for i in range(33)]]
    p = Polygon(pts).buffer(0)
    p = p.buffer(-0.8, resolution=RES).buffer(0.8, resolution=RES)
    return p.buffer(grow, resolution=RES) if grow else p


def clean_ring(coords, tol=0.02):
    out = []
    for c in list(coords)[:-1]:
        if not out or math.dist(c, out[-1]) > tol:
            out.append(c)
    if math.dist(out[0], out[-1]) <= tol:
        out.pop()
    return out


def prism(poly, z0, z1, taper=0.0):
    """Extrude a shapely (multi)polygon from z0 to z1 (z1 > z0). taper>0 shrinks toward z1."""
    poly = poly.simplify(0.01)
    geoms = [g for g in getattr(poly, "geoms", [poly]) if g.area > 0.01]
    solid = None
    for g in geoms:
        wp = cq.Workplane("XY").workplane(offset=z0).polyline(clean_ring(g.exterior.coords)).close()
        s = wp.extrude(z1 - z0, taper=taper) if taper else wp.extrude(z1 - z0)
        for hole in g.interiors:
            s = s.cut(cq.Workplane("XY").workplane(offset=z0 - 0.01)
                      .polyline(clean_ring(hole.coords)).close().extrude(z1 - z0 + 0.02))
        solid = s if solid is None else solid.union(s)
    return solid


def prism_down(poly, z_top, z_bot, taper=0.0):
    """Extrude from z_top toward -z (used for the back cover's bed chamfer)."""
    s = prism(poly, -z_top, -z_bot, taper)
    return s.mirror("XY")


def bevel(poly, z_base, z_tip, n=8):
    """45 deg bevel as n stacked slabs offset by shapely (robust where a CQ taper self-intersects).
    z_base: full-size end, z_tip: inset end (may be above or below z_base)."""
    h = abs(z_tip - z_base) / n
    sgn = 1 if z_tip > z_base else -1
    solid = None
    for i in range(n):
        g = poly.buffer(-(i + 0.5) * h, resolution=RES) if i else poly
        za = z_base + sgn * i * h
        zb = z_base + sgn * (i + 1) * h
        lo, hi = min(za, zb), max(za, zb)
        s = prism(g, lo - (0.001 if i else 0), hi + (0.001 if i < n - 1 else 0))
        if s is None:
            break
        solid = s if solid is None else solid.union(s)
    return solid


def tab_section(grow=0.0):
    """Dovetail section in (x, z): wide at the leaf back, narrow towards the front."""
    t = Polygon([(TAB_CX - TAB_HW0, TAB_Z0), (TAB_CX + TAB_HW0, TAB_Z0),
                 (TAB_CX + TAB_HW1, TAB_Z1), (TAB_CX - TAB_HW1, TAB_Z1)])
    return t.buffer(grow, join_style=2) if grow else t


def tab_solid(section, y_from, y_to):
    """Extrude an (x, z) polygon along -y from y_from to y_to (y_to < y_from)."""
    pts = list(section.exterior.coords)[:-1]
    return cq.Workplane("XZ", origin=(0, y_from, 0)).polyline(pts).close().extrude(y_from - y_to)


def cyl(xy, d, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).center(*xy).circle(d / 2).extrude(z1 - z0)


# ---------------------------------------------------------------------------------------
def build():
    outer = outer_outline()
    sprout = sprout_outline()
    board = board_poly()
    head_board = board.intersection(box(-1, -34.5, 29, 1))
    cavity = outer.buffer(-WALL, resolution=RES).intersection(box(-50, -100, 80, GAP))
    cavity = unary_union([cavity, board.buffer(GAP, resolution=RES).intersection(box(-50, BOTTOM_Y + BOTTOM_WALL, 80, 50))])
    cavity = cavity.intersection(box(-50, BOTTOM_Y + BOTTOM_WALL, 80, GAP))
    # ledge band overlaps 0.5 mm into the wall so it fuses with it (no edge-only contact)
    ledge = board.buffer(GAP + 0.5, resolution=RES).difference(board.buffer(-LEDGE, resolution=RES))
    ledge = ledge.intersection(box(-50, BOTTOM_Y + BOTTOM_WALL - 0.5, 80, GAP + 0.5)).intersection(
        outer.buffer(-0.3, resolution=RES))

    # ---- face (front shell) ----
    face = prism(outer, Z_SEAM, Z_FRONT - CHAMFER)
    face = face.union(bevel(outer, Z_FRONT - CHAMFER, Z_FRONT))
    face = face.cut(prism(cavity, Z_SEAM - 0.1, Z_FACE_IN))
    face = face.union(prism(ledge, 0.0, Z_FACE_IN + 0.01))
    # tongue groove in the top wall
    groove = box(4.0, GAP + 0.8, 24.0, GAP + 0.8 + GROOVE_W)
    face = face.cut(prism(groove, Z_SEAM - 0.1, Z_SEAM + GROOVE_H))
    # stake exit notch through the bottom wall (open toward the seam)
    notch = box(9 - GAP, BOTTOM_Y - 1, 19 + GAP, BOTTOM_Y + BOTTOM_WALL + 0.5)
    face = face.cut(prism(notch, Z_SEAM - 0.1, 0.1))
    # screw bosses with blind pilots
    for xy in SCREW_XY:
        face = face.union(cyl(xy, FACE_BOSS_D, Z_SEAM, Z_FACE_IN + 0.01))
        face = face.cut(cyl(xy, PILOT_D, Z_SEAM - 0.1, Z_FRONT - SKIN_OVER_PILOT))
    # front details
    for ref in ("D2", "D3"):
        x, y = part_pos(ref)
        face = face.union(cyl((x, y), PUPIL_D + 2 * TUBE_WALL, TUBE_Z0, Z_FACE_IN + 0.01))
        eye = affinity.scale(Point(x, y).buffer(1, resolution=16), EYE_W / 2, EYE_H / 2)
        face = face.cut(prism(eye, Z_FRONT - EYE_DEPTH, Z_FRONT + 0.1))
        face = face.cut(cyl((x, y), PUPIL_D, TUBE_Z0 - 0.1, Z_FRONT + 0.1))
    ax, ay = part_pos("U2")
    als = (cq.Workplane("XY").workplane(offset=Z_FACE_IN - 0.1).center(ax, ay).circle(ALS_D_IN / 2)
           .workplane(offset=PLATE + 0.2).circle(ALS_D_OUT / 2 + 0.1).loft())
    face = face.cut(als)
    # dew-drop tip cut through the plate (a blind recess would print as a large bridge face-down)
    r = ALS_D_IN / 2
    drop = unary_union([Point(ax, ay).buffer(r, resolution=16),
                        Polygon([(ax - r * 0.82, ay + r * 0.57), (ax + r * 0.82, ay + r * 0.57), (ax, ay + 2.3 * r)])])
    face = face.cut(prism(drop.buffer(0.3, resolution=RES).buffer(-0.3, resolution=RES), Z_FACE_IN - 0.1, Z_FRONT + 0.1))
    # ventilation for the NTC (TH1): front slots + bottom-wall slots give a through draught
    for vx in VENT_XS:
        slot = LineString([(vx, VENT_Y0), (vx, VENT_Y1)]).buffer(VENT_W / 2, resolution=RES)
        face = face.cut(prism(slot, Z_FACE_IN - 0.1, Z_FRONT + 0.1))
    for vx in BVENT_XS:
        face = face.cut(prism(box(vx - BVENT_W / 2, BOTTOM_Y - 1, vx + BVENT_W / 2, BOTTOM_Y + BOTTOM_WALL + 0.4),
                              *BVENT_Z))
    for cx in (3.6, 24.4):
        for k in (-1, 0, 1):
            ln = affinity.rotate(box(-0.25, -1.0, 0.25, 1.0), -30, origin=(0, 0))
            face = face.cut(prism(affinity.translate(ln, cx + 1.0 * k, -24.4), Z_FRONT - 0.35, Z_FRONT + 0.1))
    # pocket for the leaf tab: open at the top edge, 0.8 mm skin in front, clear of the back-cover groove
    pocket = tab_solid(tab_section(TAB_CLR), GAP + TOP_WALL + 0.2, TAB_Y_END - POCKET_END_GAP)
    face = face.cut(pocket)
    face = face.cut(prism(mouth_shape(), Z_FACE_IN - 0.1, Z_FRONT + 0.1))

    accent_cut = prism(skirt_region(), Z_BACK - 1, Z_FRONT + 1)
    face_accent = face.intersect(accent_cut)
    face_body = face.cut(accent_cut)

    # ---- leaves (separate plug-in part, green) ----
    blade = sprout.difference(outer)           # only the part outside the face outline
    leaf_p = prism(blade, Z_LEAF_BACK, Z_FRONT - CHAMFER).union(bevel(blade, Z_FRONT - CHAMFER, Z_FRONT))
    for base, ang in (((13.0, GAP + TOP_WALL + 2.2), 140), ((15.0, GAP + TOP_WALL + 2.2), 40)):
        leaf_p = leaf_p.cut(prism(leaf_vein(base, ang), Z_FRONT - 0.4, Z_FRONT + 0.1))
    leaf_p = leaf_p.union(tab_solid(tab_section(), GAP + TOP_WALL + 0.4, TAB_Y_END))

    # ---- back cover ----
    back = prism(outer, Z_BACK + CHAMFER, Z_SEAM)
    back = back.union(bevel(outer, Z_BACK + CHAMFER, Z_BACK))
    head_cav = head_board.buffer(-LEDGE, resolution=RES)
    low_cav = outer.buffer(-WALL, resolution=RES).intersection(
        box(-50, BOTTOM_Y + BOTTOM_WALL, 80, -34 - LEDGE - 0.8))
    back = back.cut(prism(unary_union([head_cav, low_cav]), Z_BACK_IN, Z_SEAM + 0.1))
    # TP1-TP10 access (A-202): window through the back plate over the test-pad column (board x 12.73/15.27, y 36.5-46.66)
    back = back.cut(prism(box(11.0, -46.9, 17.0, -35.5), Z_BACK - 0.1, Z_BACK_IN + 0.01))
    for xy in SCREW_XY:
        back = back.union(cyl(xy, BACK_BOSS_D, Z_BACK_IN - 0.01, Z_SEAM).intersect(prism(outer, Z_BACK, Z_SEAM)))
        back = back.cut(cyl(xy, CLEAR_D, Z_SCREW_HEAD - 0.1, Z_SEAM + 0.1))
        back = back.cut(cyl(xy, CBORE_D, Z_BACK - 0.1, Z_SCREW_HEAD))
    tongue = box(4.0 + 0.3, GAP + 0.8 + TONGUE_CLR, 24.0 - 0.3, GAP + 0.8 + GROOVE_W - TONGUE_CLR)
    back = back.union(prism(tongue, Z_SEAM - 0.01, Z_SEAM + GROOVE_H - 0.2))
    txt = (cq.Workplane("XY").workplane(offset=Z_BACK).center(14, -16)
           .transformed(rotate=(0, 180, 0)).text("plant buddy", 3.4, -0.5, combine=False,
                                                  halign="center", valign="center")
           .translate((0, 0, -0.1)))  # start below the face: a coplanar cut leaves a skin
    back = back.cut(txt)
    heart = unary_union([Point(13.2, -22.0).buffer(0.9, resolution=12), Point(14.8, -22.0).buffer(0.9, resolution=12),
                         Polygon([(12.35, -22.3), (15.65, -22.3), (14.0, -24.3)])]).buffer(0)
    back = back.cut(prism(heart, Z_BACK - 0.1, Z_BACK + 0.4))

    # ---- mouth button cap ----
    m_in = mouth_shape(-CAP_CLR)
    mouth = prism(m_in, Z_FACE_IN - 0.01, Z_FRONT + CAP_PROUD - 0.3)
    mouth = mouth.union(prism(m_in, Z_FRONT + CAP_PROUD - 0.3, Z_FRONT + CAP_PROUD, taper=40))
    mouth = mouth.union(prism(mouth_shape(CAP_FLANGE), Z_FACE_IN - CAP_FLANGE_T, Z_FACE_IN))

    return {"face_body": face_body, "face_accent": face_accent, "leaf": leaf_p, "back": back, "mouth": mouth}


if __name__ == "__main__":
    for k, v in build().items():
        s = v.val()
        bb = s.BoundingBox()
        print(k, len(v.solids().vals()), round(s.Volume(), 1), s.isValid(),
              [round(a, 2) for a in (bb.xmin, bb.xmax, bb.ymin, bb.ymax, bb.zmin, bb.zmax)])
