"""Dump the routed Plant Buddy board (footprints, courtyards, outline) to board.json.

Run with KiCad's python. Coordinates: board mm, origin at the head's top-left, y down.
"""
import json, os, pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, "..", "hardware", "pcb", "release", "plant_buddy.kicad_pcb")
b = pcbnew.LoadBoard(PCB)
mm = pcbnew.ToMM
poly = pcbnew.SHAPE_POLY_SET()
b.GetBoardPolygonOutlines(poly, False)
ob = poly.BBox()
ox, oy = mm(ob.GetX()), mm(ob.GetY())
out = {"origin_kicad": [ox, oy], "thickness": mm(b.GetDesignSettings().GetBoardThickness()),
       "edge_bbox": [0, 0, mm(ob.GetWidth()), mm(ob.GetHeight())], "parts": [], "outline": []}
for fp in b.GetFootprints():
    side = "bottom" if fp.IsFlipped() else "top"
    lay = pcbnew.B_CrtYd if fp.IsFlipped() else pcbnew.F_CrtYd
    cy = fp.GetCourtyard(lay)
    if cy.OutlineCount():
        bb = cy.BBox()
        crt = [mm(bb.GetX()) - ox, mm(bb.GetY()) - oy, mm(bb.GetRight()) - ox, mm(bb.GetBottom()) - oy]
    else:
        crt = None
    pads = [[mm(p.GetBoundingBox().GetX()) - ox, mm(p.GetBoundingBox().GetY()) - oy,
             mm(p.GetBoundingBox().GetRight()) - ox, mm(p.GetBoundingBox().GetBottom()) - oy]
            for p in fp.Pads()]
    out["parts"].append({"ref": fp.GetReference(), "fp": fp.GetFPIDAsString(), "side": side,
                         "x": mm(fp.GetPosition().x) - ox, "y": mm(fp.GetPosition().y) - oy,
                         "rot": fp.GetOrientationDegrees(), "courtyard": crt, "pads": pads})
o = poly.Outline(0)
out["outline"] = [[mm(o.CPoint(i).x) - ox, mm(o.CPoint(i).y) - oy] for i in range(o.PointCount())]
json.dump(out, open(os.path.join(HERE, "board.json"), "w"), indent=1)
for p in sorted(out["parts"], key=lambda p: p["ref"]):
    c = p["courtyard"]
    print(f'{p["ref"]:5s} {p["side"]:6s} ({p["x"]:6.2f},{p["y"]:6.2f}) crt {[round(v,2) for v in c] if c else None}')
print("outline pts", len(out["outline"]), "bbox", out["edge_bbox"], "t", out["thickness"])
