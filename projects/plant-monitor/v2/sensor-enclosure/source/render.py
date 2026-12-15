"""Z-buffered colour preview renders of the Plant Buddy case (numpy + matplotlib, no GUI).

Run after check_and_export.py (reads stl/ and print/). Writes out/preview.png, out/front_closeup.png and out/print_plates.png.
"""
import os
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = os.path.dirname(os.path.abspath(__file__))
RES = 600
COL = {"face_body": (1.0, 0.80, 0.18), "face_accent": (0.30, 0.68, 0.30), "leaf": (0.30, 0.68, 0.30),
       "back": (0.80, 0.42, 0.26), "mouth": (1.0, 0.45, 0.45), "pcb": (0.10, 0.35, 0.20)}


def view_matrix(elev, azim):
    az, el = np.radians(azim), np.radians(elev)
    cam = np.array([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)])
    right = np.cross([0, 0, 1], cam)
    right /= np.linalg.norm(right)
    return cam, right, np.cross(cam, right)


def render(meshes, colors, elev, azim, scale=6.5):
    cam, right, up = view_matrix(elev, azim)
    light = cam * 0.7 + right * -0.4 + up * 0.5
    light /= np.linalg.norm(light)
    img = np.ones((RES, RES, 3))
    zbuf = np.full((RES, RES), -1e9)
    for mesh, col in zip(meshes, colors):
        for t, n in zip(mesh.triangles, mesh.face_normals):
            if n @ cam < -0.05:
                continue
            sx = t @ right * scale + RES / 2
            sy = RES / 2 - t @ up * scale
            dz = t @ cam
            x0, x1 = int(max(sx.min(), 0)), int(min(sx.max() + 1, RES - 1))
            y0, y1 = int(max(sy.min(), 0)), int(min(sy.max() + 1, RES - 1))
            if x1 <= x0 or y1 <= y0:
                continue
            xs, ys = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
            d = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
            if abs(d) < 1e-9:
                continue
            l0 = ((sy[1] - sy[2]) * (xs - sx[2]) + (sx[2] - sx[1]) * (ys - sy[2])) / d
            l1 = ((sy[2] - sy[0]) * (xs - sx[2]) + (sx[0] - sx[2]) * (ys - sy[2])) / d
            l2 = 1 - l0 - l1
            m = (l0 >= -0.01) & (l1 >= -0.01) & (l2 >= -0.01)
            z = l0 * dz[0] + l1 * dz[1] + l2 * dz[2]
            sub = zbuf[y0:y1 + 1, x0:x1 + 1]
            upd = m & (z > sub)
            sub[upd] = z[upd]
            shade = 0.3 + 0.7 * max(n @ light, 0)
            img[y0:y1 + 1, x0:x1 + 1][upd] = np.array(col) * shade
    return img


def upright(m, dz=0.0, up=0.0):
    """Case frame (front +z, head +y) -> view frame (front -y, head +z), centred."""
    m = m.copy()
    x, y, z = m.vertices.T.copy()
    m.vertices = np.column_stack([x - 14, -(z + dz), y + 22 + up])
    return m


def main():
    names = ["face_body", "face_accent", "leaf", "back", "mouth"]
    parts = {k: trimesh.load(f"{HERE}/stl/assembled_{k}.stl") for k in names}
    pcb = trimesh.load(f"{HERE}/stl/proxy_pcb.stl")
    asm = [upright(parts[k]) for k in names]
    cols = [COL[k] for k in names]
    explode = {"face_body": 12, "face_accent": 12, "leaf": 12, "mouth": 22, "back": -12}
    exp = [upright(parts[k], explode[k], 8 if k == "leaf" else 0) for k in names] + [upright(pcb)]
    views = [("front 3/4", asm, cols, 15, -60), ("front", asm, cols, 0, -90),
             ("back 3/4", asm, cols, 15, 60), ("side", asm, cols, 5, 0),
             ("exploded", exp, cols + [COL["pcb"]], 12, -35)]
    fig, axs = plt.subplots(1, 5, figsize=(25, 6))
    for ax, (name, ms, cs, el, az) in zip(axs.flat, views):
        ax.imshow(render(ms, cs, el, az, scale=7.5 if name != "exploded" else 6.0))
        ax.set_title(name, fontsize=14)
        ax.axis("off")
    fig.tight_layout()
    fig.savefig(f"{HERE}/out/preview.png", dpi=80)

    fig, axs = plt.subplots(1, 2, figsize=(14, 7))
    for ax, (name, el, az) in zip(axs, (("front close-up", 0, -90), ("front 3/4 close-up", 20, -60))):
        ax.imshow(render(asm[:3] + asm[4:], [cols[0], cols[1], cols[2], cols[4]], el, az, scale=9.0))
        ax.set_title(name, fontsize=13)
        ax.axis("off")
    fig.tight_layout()
    fig.subplots_adjust(top=0.93)
    fig.savefig(f"{HERE}/out/front_closeup.png", dpi=80)

    pr = {"PB_face_yellow_extruder1": COL["face_body"], "PB_face_green_extruder2": COL["face_accent"],
          "PB_leaves_green": COL["leaf"], "PB_back_terracotta": COL["back"], "PB_mouth_button_coral": COL["mouth"]}
    meshes = {k: trimesh.load(f"{HERE}/print/{k}.stl") for k in pr}
    plates = [("face (front down, dual extrusion)", ["PB_face_yellow_extruder1", "PB_face_green_extruder2"]),
              ("leaves (back down)", ["PB_leaves_green"]), ("back (back down)", ["PB_back_terracotta"]), ("mouth cap (flange down)", ["PB_mouth_button_coral"])]
    fig, axs = plt.subplots(1, 4, figsize=(24, 6))
    for ax, (title, keys) in zip(axs, plates):
        ms = []
        for k in keys:
            m = meshes[k].copy()
            m.vertices -= [16, 32, 0]
            ms.append(m)
        ax.imshow(render(ms, [pr[k] for k in keys], 35, -60, scale=6.5))
        ax.set_title(title, fontsize=13)
        ax.axis("off")
    fig.tight_layout()
    fig.subplots_adjust(top=0.92)
    fig.savefig(f"{HERE}/out/print_plates.png", dpi=80)


if __name__ == "__main__":
    main()
