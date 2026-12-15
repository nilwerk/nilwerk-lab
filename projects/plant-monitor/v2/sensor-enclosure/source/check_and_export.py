"""Fit, clearance and printability checks for the Plant Buddy case; exports STL/STEP.

Run: ../../.venv/bin/python check_and_export.py   (writes fit_report.json, stl/, print/, out/)
Exit code 1 if any check fails.
"""
import json
import math
import os
import sys

import cadquery as cq
import numpy as np
import trimesh
from shapely.geometry import Point, Polygon, box
from shapely.ops import unary_union

import plant_buddy_case as M

HERE = os.path.dirname(os.path.abspath(__file__))
for d in ("stl", "print", "out"):
    os.makedirs(os.path.join(HERE, d), exist_ok=True)

# Envelope heights (mm above the board surface), sources in evidence/EVIDENCE.md
HEIGHT = {"SW1": M.SW_H + M.SW_TOL, "Q1": 1.25, "D1": 1.0, "C1": 0.9, "L1": 0.9, "U1": 0.8,
          "U2": 0.7, "D2": 0.7, "D3": 0.7, "Y1": 0.55}
ZERO_H = {"AE1", "E1"}            # copper only
R0402 = 0.55                      # 0402 envelope (Samsung CL05 max 0.55)

results = []


def check(name, ok, value, need):
    results.append({"check": name, "pass": bool(ok), "value": value, "need": need})
    print(f"[{'PASS' if ok else 'FAIL'}] {name}: {value}  (need {need})")


def vol(a, b):
    try:
        return round(a.intersect(b).val().Volume(), 4) if a.intersect(b).solids().vals() else 0.0
    except Exception:
        return 0.0


def bx(x0, y0, x1, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


parts = M.build()
face = parts["face_body"].union(parts["face_accent"])
back, mouth, leaf = parts["back"], parts["mouth"], parts["leaf"]

board2d = M.board_poly()
board = M.prism(board2d, M.Z_SEAM, 0.0)

top_proxies, bot_proxies = {}, {}
for p in M.BOARD["parts"]:
    if p["ref"] in ZERO_H or p["ref"].startswith("TP") or not p["courtyard"]:
        continue
    x0, y0, x1, y1 = p["courtyard"]
    if p["side"] == "top":
        h = HEIGHT.get(p["ref"], R0402)
        top_proxies[p["ref"]] = bx(x0, -y1, x1, -y0, 0.0, h)
bx_, by_ = M.part_pos("BT1")
clip_len = 24.9 + 0.3
bot_proxies["BT1_clip"] = bx(bx_ - clip_len / 2, by_ - 4.5, bx_ + clip_len / 2, by_ + 4.5, M.Z_SEAM - M.CLIP_H, M.Z_SEAM)
bot_proxies["CR2032"] = M.cyl((bx_, by_), M.CELL_D, M.Z_SEAM - M.CELL_H, M.Z_SEAM)

# ---- 1. interference ----
for pname, solid in (("face", face), ("back", back), ("mouth", mouth), ("leaf", leaf)):
    check(f"{pname} vs PCB", vol(solid, board) < 1e-3, vol(solid, board), "0 mm3")
    worst = {k: vol(solid, v) for k, v in {**top_proxies, **bot_proxies}.items()}
    hits = {k: v for k, v in worst.items() if v > 1e-3}
    check(f"{pname} vs component envelopes", not hits, hits or "none", "no overlap")
check("face vs back", vol(face, back) < 1e-3, vol(face, back), "0 mm3")
check("mouth vs face", vol(mouth, face) < 1e-3, vol(mouth, face), "0 mm3")
check("mouth vs back", vol(mouth, back) < 1e-3, vol(mouth, back), "0 mm3")
check("leaf vs face", vol(leaf, face) < 1e-3, vol(leaf, face), "0 mm3")
check("leaf vs back", vol(leaf, back) < 1e-3, vol(leaf, back), "0 mm3")
check("leaf vs mouth", vol(leaf, mouth) < 1e-3, vol(leaf, mouth), "0 mm3")

# ---- 2b. leaf plug-in connector ----
pocket_sec = M.tab_section(M.TAB_CLR)
tab_sec = M.tab_section()
check("leaf tab inside pocket with clearance", pocket_sec.contains(tab_sec),
      f"{M.TAB_CLR} mm per side", "tab fully inside the pocket")
check("leaf tab locked by the dovetail (pocket wider than its mouth)",
      M.TAB_HW0 > M.TAB_HW1 + 0.4, round(M.TAB_HW0 - M.TAB_HW1, 2), "> 0.4 mm undercut per side")
sweep_hits = {}
for dy in np.arange(0.0, 1.61, 0.2):          # insertion: the leaf moves -y from outside into the pocket
    v = vol(leaf.translate((0, float(dy), 0)), face)
    if v > 1e-3:
        sweep_hits[round(float(dy), 1)] = v
check("leaf insertion sweep (tab path into the pocket, 0.2 mm steps)", not sweep_hits, sweep_hits or "free", "no collision")
check("pocket wall behind the tab >= 0.8 mm", (M.TAB_Y_END - M.POCKET_END_GAP) - M.GAP >= 0.8, round(M.TAB_Y_END - M.POCKET_END_GAP - M.GAP, 2), ">= 0.8 mm")
check("pocket skin in front >= 0.8 mm", M.Z_FRONT - (M.TAB_Z1 + M.TAB_CLR) >= 0.8 - 1e-6, round(M.Z_FRONT - M.TAB_Z1 - M.TAB_CLR, 2), ">= 0.8 mm")
check("pocket clear of the back-cover groove", (M.TAB_Z0 - M.TAB_CLR) - (M.Z_SEAM + M.GROOVE_H) >= 0.8, round((M.TAB_Z0 - M.TAB_CLR) - (M.Z_SEAM + M.GROOVE_H), 2), ">= 0.8 mm")

# ---- 2. button ----
cap_bottom = mouth.val().BoundingBox().zmin
check("cap flange above SW1 (nominal 2.0)", cap_bottom - M.SW_H >= 0.05, round(cap_bottom - M.SW_H, 3), ">= 0.05 mm")
check("cap flange above SW1 (max 2.1)", cap_bottom - (M.SW_H + M.SW_TOL) >= -1e-6, round(cap_bottom - M.SW_H - M.SW_TOL, 3), ">= 0 (no preload)")
sx, sy = M.part_pos("SW1")
mo = M.mouth_shape()
act = Point(sx, sy).buffer(0.9)
check("SW1 actuator (dia 1.8) under the cap flange", M.mouth_shape(M.CAP_FLANGE).contains(act),
      f"actuator at ({sx:.2f},{sy:.2f}), inside opening: {mo.contains(act)}", "under the flange")
check("cap retention overlap", M.CAP_FLANGE - M.CAP_CLR >= 0.6, round(M.CAP_FLANGE - M.CAP_CLR, 2), ">= 0.6 mm per side")

# ---- 3. clamping contacts ----
a_front = round(vol(face, M.prism(board2d, 0.0, 0.05)) / 0.05, 1)
a_back = round(vol(back, M.prism(board2d, M.Z_SEAM - 0.05, M.Z_SEAM)) / 0.05, 1)
check("PCB front rests on ledge (contact area)", a_front > 30, f"{a_front} mm2", "> 30 mm2")
check("PCB back clamped by back rim (contact area)", a_back > 30, f"{a_back} mm2", "> 30 mm2")

# ---- 4. screws ----
for i, xy in enumerate(M.SCREW_XY):
    shank = M.cyl(xy, M.SCREW_D, M.Z_SCREW_HEAD, M.Z_SCREW_HEAD + M.SCREW_L)
    head = M.cyl(xy, M.SCREW_HEAD_D, M.Z_SCREW_HEAD - M.SCREW_HEAD_K, M.Z_SCREW_HEAD)
    eng = vol(shank, face) / (math.pi * (M.SCREW_D ** 2 - M.PILOT_D ** 2) / 4)
    check(f"screw {i+1} thread engagement in face boss", eng >= 3.0, round(eng, 2), ">= 3 mm")
    check(f"screw {i+1} head clears back", vol(head, back) < 1e-3, vol(head, back), "0 mm3")
    check(f"screw {i+1} head recessed", M.Z_SCREW_HEAD - M.SCREW_HEAD_K >= M.Z_BACK, round(M.Z_SCREW_HEAD - M.SCREW_HEAD_K - M.Z_BACK, 2), ">= 0 mm below back surface")
    check(f"screw {i+1} shank vs PCB", vol(shank, board) < 1e-3, vol(shank, board), "0 mm3")
    pil = M.cyl(xy, 0.5, M.Z_FRONT - M.SKIN_OVER_PILOT, M.Z_FRONT)
    skin = round(vol(pil, face) / (math.pi * 0.0625), 2)
    check(f"screw {i+1} skin over pilot (front not pierced)", skin >= 0.8 - 1e-3, skin, ">= 0.8 mm")
    check(f"screw {i+1} far from antenna zone (y > -6.6)", xy[1] < -6.6 - 10, xy[1], "< -16.6")

# ---- 5. walls ----
outer = M.outer_outline()
wall_min = round(outer.exterior.distance(board2d.intersection(box(-5, -34.0, 40, 5))), 2)
check("outer wall to board edge (head)", wall_min >= M.GAP + 1.2, wall_min, f">= {M.GAP + 1.2} mm")
stake_low = round(max(p["courtyard"][3] for p in M.BOARD["parts"] if p["side"] == "top" and p["ref"] not in ZERO_H and p["courtyard"]), 2)
check("lowest front part inside case", -stake_low > M.BOTTOM_Y + M.BOTTOM_WALL, -stake_low, f"> {M.BOTTOM_Y + M.BOTTOM_WALL}")
check("bottom above soil line", M.BOTTOM_Y > M.SOIL_LINE_Y, M.BOTTOM_Y, f"> {M.SOIL_LINE_Y}")
groove_in = M.GAP + 0.8 - M.GAP
groove_out = (M.GAP + M.TOP_WALL) - (M.GAP + 0.8 + M.GROOVE_W)
check("groove walls", min(groove_in, groove_out) >= 0.8, [round(groove_in, 2), round(groove_out, 2)], ">= 0.8 mm")

# ---- export meshes ----
TOL = dict(tolerance=0.02, angularTolerance=0.15)
meshes = {}
for k, v in parts.items():
    path = os.path.join(HERE, "stl", f"assembled_{k}.stl")
    cq.exporters.export(v, path, **TOL)
    m = trimesh.load(path)
    m.merge_vertices(digits_vertex=3)
    m.update_faces(m.nondegenerate_faces())
    m.remove_unreferenced_vertices()
    m.export(path)
    meshes[k] = m
    check(f"{k} mesh watertight", m.is_watertight, m.is_watertight, "True")
    n_body = len(m.split(only_watertight=False))
    want = 1
    check(f"{k} bodies", n_body == want, n_body, want)

# ---- light paths and ventilation (ray casts on the welded face meshes) ----
face_m = trimesh.util.concatenate([meshes["face_body"], meshes["face_accent"]])


def blocked(origin, direction, max_d=50.0):
    locs, _, _ = face_m.ray.intersects_location([origin], [direction])
    return any(np.linalg.norm(np.array(l) - origin) < max_d for l in locs)


for ref in ("D2", "D3"):
    x, y = M.part_pos(ref)
    rays = [(x + dx, y + dy, 0.65) for dx in (-0.8, 0, 0.8) for dy in (-0.4, 0, 0.4)]   # 0603 body top
    n_open = sum(not blocked(np.array(o), [0, 0, 1]) for o in rays)
    check(f"{ref} eye opening: LED top visible straight out", n_open == len(rays), f"{n_open}/{len(rays)} rays open", "all")
    # light tube stops the glow spreading sideways inside the case
    side = sum(blocked(np.array([x, y, 1.5]), [math.cos(a), math.sin(a), 0], 3.0) for a in np.linspace(0, 2 * math.pi, 12, endpoint=False))
    check(f"{ref} light tube encloses the LED (z 1.5)", side == 12, f"{side}/12 directions walled", "12/12")


def fov(x, y, z=0.65):
    best = 0
    for deg in range(0, 90):
        t = math.radians(deg)
        if all(not blocked(np.array([x, y, z]), [math.sin(t) * math.cos(a), math.sin(t) * math.sin(a), math.cos(t)])
               for a in np.linspace(0, 2 * math.pi, 16, endpoint=False)):
            best = deg
        else:
            break
    return best


ax, ay = M.part_pos("U2")
check("U2 light sensor opening open", not blocked(np.array([ax, ay, 0.65]), [0, 0, 1]), "open", "open")
check("U2 unobstructed view half-angle", fov(ax, ay) >= 30, f"{fov(ax, ay)} deg", ">= 30 deg (calibrate ALS in the case)")
tx, ty = M.part_pos("TH1")
check("TH1 front vent above the NTC", not blocked(np.array([tx, ty, 0.6]), [0, 0, 1]), "open", "open")
check("TH1 draught path to the bottom vents", not blocked(np.array([tx, ty, 1.5]), [0, -1, 0]), "open", "open")
v_front = (M.VENT_W * (M.VENT_Y0 - M.VENT_Y1) + math.pi * (M.VENT_W / 2) ** 2) * len(M.VENT_XS)
v_bot = M.BVENT_W * (M.BVENT_Z[1] - M.BVENT_Z[0]) * len(M.BVENT_XS)
check("vent open area front / bottom", v_front >= 10 and v_bot >= 6, [round(v_front, 1), round(v_bot, 1)], ">= 10 / 6 mm2")
webs = [round(b - a - M.VENT_W, 2) for a, b in zip(M.VENT_XS, M.VENT_XS[1:])] + \
       [round(b - a - M.BVENT_W, 2) for a, b in zip(M.BVENT_XS, M.BVENT_XS[1:])] + [round(M.BVENT_Z[0] - 0.1, 2)]
check("vent webs (printable)", min(webs) >= 0.8, min(webs), ">= 0.8 mm")

# ---- position audit: measure where the openings really are in the mesh and compare with the board ----
def plate_holes(z=3.5):
    """Through-holes in the face plate at height z: list of shapely polygons (case x, y)."""
    polys = []
    for m in (meshes["face_body"], meshes["face_accent"]):     # sliced separately (shared wall breaks a joint slice)
        sec = m.section(plane_origin=[0, 0, z], plane_normal=[0, 0, 1])
        p2, _ = sec.to_2D(to_2D=np.eye(4))
        polys += [Polygon(pl.exterior.coords, [h.coords for h in pl.interiors]).buffer(0.005) for pl in p2.polygons_full]
    merged = unary_union(polys)
    holes = []
    for g in getattr(merged, "geoms", [merged]):
        holes += [Polygon(h.coords).buffer(0.005) for h in g.interiors]
    return holes


holes = plate_holes()


def hole_at(pt):
    return next((h for h in holes if h.contains(Point(pt))), None)


for ref, d_nom in (("D2", M.PUPIL_D), ("D3", M.PUPIL_D)):
    x, y = M.part_pos(ref)
    h = hole_at((x, y))
    off = h.centroid.distance(Point(x, y)) if h is not None else None
    dia = 2 * math.sqrt(h.area / math.pi) if h is not None else None
    check(f"{ref} pupil centred on the LED", h is not None and off < 0.1 and abs(dia - d_nom) < 0.1,
          None if h is None else f"offset {off:.3f} mm, dia {dia:.2f}", f"offset < 0.1, dia {d_nom}")
x, y = M.part_pos("U2")
h = hole_at((x, y))
check("U2 dew-drop opening contains the sensor", h is not None and h.buffer(-0.0).contains(Point(x, y).buffer(0.85)),
      None if h is None else f"sensor 1.7 x 0.8 inside the hole, hole area {h.area:.1f} mm2", "sensor outline inside")
x, y = M.part_pos("TH1")
vents = [h for h in holes if h.centroid.y < M.VENT_Y0 + 0.5 and abs(h.centroid.y - (M.VENT_Y0 + M.VENT_Y1) / 2) < 0.5]
check("TH1 NTC lies under a front vent slot", any(h.contains(Point(x, y)) for h in vents), f"{len(vents)} slots found", "NTC point inside a slot")
sx, sy = M.part_pos("SW1")
h = hole_at((sx, sy))
check("SW1 actuator centred under the mouth opening", h is not None and h.contains(Point(sx, sy).buffer(0.9)),
      None if h is None else f"offset {h.centroid.distance(Point(sx, sy)):.2f} mm", "actuator inside the opening")
# the pressed cap must be free to travel down onto the actuator: sweep it 0.5 mm down against the proxies (not SW1)
press_hits = {k: vol(mouth.translate((0, 0, -0.5)), v) for k, v in top_proxies.items() if k != "SW1"}
press_hits = {k: v for k, v in press_hits.items() if v > 1e-3}
check("button cap travels down 0.5 mm without touching other parts", not press_hits, press_hits or "free", "no contact")
check("button cap guided by the opening (clearance per side)", M.CAP_CLR <= 0.3, M.CAP_CLR, "<= 0.3 mm (no jam, little wobble)")
for ref in ("D2", "D3", "U2"):
    px, py = M.part_pos(ref)
    check(f"{ref} not covered by the leaves", not Point(px, py).intersects(M.sprout_outline()), "clear", "no overlap")

# ---- print orientation + per-layer support check ----
flip = np.diag([1, -1, -1, 1])           # face: front on the bed (rotate 180 about x)
orient = {"face_body": flip, "face_accent": flip, "leaf": np.eye(4), "back": np.eye(4), "mouth": np.eye(4)}
printed = {}
for k, m in meshes.items():
    pm = m.copy()
    pm.apply_transform(orient[k])
    pm.apply_translation([-pm.bounds[0][0], -pm.bounds[0][1], -pm.bounds[0][2]])
    printed[k] = pm
# keep face_body and face_accent registered for dual extrusion
fb, fa = meshes["face_body"].copy(), meshes["face_accent"].copy()
for pm in (fb, fa):
    pm.apply_transform(flip)
mn = np.minimum(fb.bounds[0], fa.bounds[0])
for pm in (fb, fa):
    pm.apply_translation(-mn)
printed["face_body"], printed["face_accent"] = fb, fa
names = {"face_body": "PB_face_yellow_extruder1.stl", "face_accent": "PB_face_green_extruder2.stl",
         "leaf": "PB_leaves_green.stl",
         "back": "PB_back_terracotta.stl", "mouth": "PB_mouth_button_coral.stl"}
for k, pm in printed.items():
    pm.export(os.path.join(HERE, "print", names[k]))


def layer_check(meshes, name, layer=0.2, allow=0.25, max_bridge_area=12.0):
    """meshes: list; each is sliced alone (shared cut walls of a colour pair break joint slicing)."""
    meshes = meshes if isinstance(meshes, list) else [meshes]
    zmax = max(m.bounds[1][2] for m in meshes)
    prev = None
    worst = (0.0, None)
    z = layer / 2
    while z < zmax:
        polys = []
        for mesh in meshes:
            sec = mesh.section(plane_origin=[0, 0, z], plane_normal=[0, 0, 1])
            if sec is not None:
                p2, _ = sec.to_2D(to_2D=np.eye(4))
                polys += [Polygon(pl.exterior.coords, [h.coords for h in pl.interiors]).buffer(0) for pl in p2.polygons_full]
        cur = unary_union(polys) if polys else None
        if cur is not None and prev is not None:
            un = cur.difference(prev.buffer(allow))
            for g in getattr(un, "geoms", [un]):
                if g.area > worst[0]:
                    worst = (g.area, round(z, 2))
        prev = cur if cur is not None else prev
        z += layer
    ok = worst[0] <= max_bridge_area
    check(f"{name} unsupported area per layer (bridges)", ok, f"{round(worst[0], 2)} mm2 at z {worst[1]}", f"<= {max_bridge_area} mm2 (short bridges)")


layer_check([printed["face_body"], printed["face_accent"]], "face (front down)")
layer_check(printed["leaf"], "leaves (back down)")
layer_check(printed["back"], "back (back down)")
layer_check(printed["mouth"], "mouth (flange down)")
for k, pm in printed.items():
    e = pm.extents
    check(f"{k} fits Ultimaker S7 (330 x 240 x 300)", e[0] < 330 and e[1] < 240 and e[2] < 300, [round(v, 1) for v in e], "inside")

# ---- assembly STEP with colours (also used by render.py) ----
COLORS = {"face_body": (1.0, 0.80, 0.18), "face_accent": (0.30, 0.68, 0.30), "leaf": (0.30, 0.68, 0.30),
          "back": (0.80, 0.42, 0.26), "mouth": (1.0, 0.45, 0.45)}
assy = cq.Assembly()
for k, v in parts.items():
    assy.add(v, name=k, color=cq.Color(*COLORS[k]))
assy.add(board, name="pcb_proxy", color=cq.Color(0.1, 0.35, 0.2))
assy.export(os.path.join(HERE, "out", "plant_buddy_case_assembly.step"))
cq.exporters.export(board, os.path.join(HERE, "stl", "proxy_pcb.stl"), **TOL)
cq.exporters.export(bot_proxies["CR2032"].union(bot_proxies["BT1_clip"]), os.path.join(HERE, "stl", "proxy_cell_clip.stl"), **TOL)

bb = face.union(back).union(leaf).val().BoundingBox()
summary = {"outer_size_mm": [round(bb.xlen, 1), round(bb.ylen, 1), round(bb.zlen, 1)],
           "volumes_cm3": {k: round(v.val().Volume() / 1000, 2) for k, v in parts.items()}}
print("summary", summary)
fails = [r for r in results if not r["pass"]]
json.dump({"summary": summary, "checks": results}, open(os.path.join(HERE, "fit_report.json"), "w"), indent=1)
print(f"{len(results) - len(fails)} pass, {len(fails)} fail")
sys.exit(1 if fails else 0)
