"""Renders the assembled device for the README (needs matplotlib, pillow, numpy).

  docs/images/render-front.png     front view to scale, with a real screen capture
  docs/images/render-exploded.png  exploded 3D view: lid, ESP32, screen, front shell

Dimensions come from hardware/case.py and the Waveshare module datasheet.
"""
import os, struct, math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

import case as C

here = os.path.dirname(os.path.abspath(__file__))
img_dir = os.path.join(here, "..", "docs", "images")


def front_view(screen_png, out_png, case_rgb=(94, 230, 176)):
    s = 8  # pixels per mm
    pad = 60
    W, H = int(C.OUT_W * s) + 2 * pad, int(C.OUT_H * s) + 2 * pad + 40
    im = Image.new("RGB", (W, H), (245, 246, 248))
    # soft shadow
    sh = Image.new("L", (W, H), 0)
    ImageDraw.Draw(sh).rounded_rectangle([pad + 10, pad + 22, pad + C.OUT_W * s + 10, pad + C.OUT_H * s + 22], 4 * s, fill=110)
    sh = sh.filter(ImageFilter.GaussianBlur(18))
    im.paste((40, 40, 50), (0, 0), sh)
    d = ImageDraw.Draw(im)
    x0, y0 = pad, pad
    dark = tuple(int(c * 0.78) for c in case_rgb)
    d.rounded_rectangle([x0, y0 + 6, x0 + C.OUT_W * s, y0 + C.OUT_H * s + 6], 4 * s, fill=dark)
    d.rounded_rectangle([x0, y0, x0 + C.OUT_W * s, y0 + C.OUT_H * s], 4 * s, fill=case_rgb)
    # screen glass (black) = module area, window shows the active display
    wx = x0 + (C.MOD_CX - C.WIN_W / 2) * s
    wy = y0 + (C.OUT_H - C.MOD_CY - C.WIN_H / 2) * s
    d.rounded_rectangle([wx - 6, wy - 6, wx + C.WIN_W * s + 6, wy + C.WIN_H * s + 6], 10, fill=(10, 10, 12))
    scr = Image.open(screen_png).convert("RGB").resize((int(C.WIN_W * s), int(C.WIN_H * s)), Image.LANCZOS)
    im.paste(scr, (int(wx), int(wy)))
    # knob
    kx, ky, kr = x0 + C.KNOB_X * s, y0 + C.OUT_H / 2 * s, 7.5 * s
    d.ellipse([kx - kr, ky - kr + 5, kx + kr, ky + kr + 5], fill=(150, 156, 160))
    d.ellipse([kx - kr, ky - kr, kx + kr, ky + kr], fill=(236, 238, 240), outline=(190, 194, 198), width=3)
    d.rounded_rectangle([kx - 4, ky - kr + 10, kx + 4, ky - kr + 40], 3, fill=(110, 115, 120))
    d.text((x0, y0 + C.OUT_H * s + 30), f"Desk Buddy - front view to scale ({C.OUT_W:.0f} x {C.OUT_H:.0f} mm case, 3.5in screen)", fill=(90, 95, 105))
    im.save(out_png)
    print("wrote", os.path.normpath(out_png))


def box_faces(x, y, z, w, h, d):
    p = np.array([[x, y, z], [x + w, y, z], [x + w, y + h, z], [x, y + h, z],
                  [x, y, z + d], [x + w, y, z + d], [x + w, y + h, z + d], [x, y + h, z + d]])
    f = [[0, 1, 2, 3], [4, 5, 6, 7], [0, 1, 5, 4], [2, 3, 7, 6], [1, 2, 6, 5], [0, 3, 7, 4]]
    return [p[i] for i in f]


def mesh_tris(m):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3]
    return v[np.asarray(mesh.tri_verts)]


def exploded(out_png):
    light = np.array([0.3, -0.6, 0.75]); light /= np.linalg.norm(light)

    def shade(polys, rgb):
        cols = []
        for p in polys:
            p = np.asarray(p)
            n = np.cross(p[1] - p[0], p[2] - p[0]); ln = np.linalg.norm(n)
            k = 0.4 + 0.6 * abs(n @ light) / ln if ln else 0.7
            cols.append(np.clip(np.array(rgb) * k, 0, 1))
        return cols

    fig = plt.figure(figsize=(12, 7), facecolor="white")
    ax = fig.add_subplot(111, projection="3d")
    gap = 60  # explode distance along depth (z)
    parts = []
    # front shell (z 0..SHELL_D)
    parts.append((mesh_tris(C.front_shell()), (0.37, 0.90, 0.69), "Front shell (printed)"))
    # screen module just behind the front plate
    mz = C.FRONT + gap
    parts.append((box_faces(C.MOD_X, C.WALL + C.GAP, mz, C.MOD_W, C.MOD_H, 2.0), (0.12, 0.13, 0.16), "3.5in ST7796S touch screen"))
    parts.append((box_faces(C.MOD_CX - C.WIN_W / 2, C.MOD_CY - C.WIN_H / 2, mz - 0.4, C.WIN_W, C.WIN_H, 0.4), (0.25, 0.45, 0.95), None))
    # encoder
    parts.append((box_faces(C.KNOB_X - 6, C.OUT_H / 2 - 6, C.FRONT + gap, 12, 12, 7), (0.55, 0.57, 0.6), "EC11 encoder"))
    parts.append((box_faces(C.KNOB_X - 3, C.OUT_H / 2 - 3, C.FRONT + gap - 14, 6, 6, 14), (0.85, 0.85, 0.88), None))
    # ESP32-S3 DevKitC (~69 x 26 mm) behind the screen
    ez = C.FRONT + C.MOD_T + 2 * gap
    parts.append((box_faces(C.MOD_CX - 34.5, C.OUT_H / 2 - 13, ez, 69, 26, 1.6), (0.05, 0.25, 0.55), "ESP32-S3 DevKitC-1"))
    parts.append((box_faces(C.MOD_CX - 30, C.OUT_H / 2 - 9, ez + 1.6, 18, 18, 3), (0.75, 0.75, 0.78), None))
    # buzzer
    parts.append((box_faces(C.KNOB_X - 6, C.OUT_H / 2 - 6, ez, 12, 12, 7), (0.1, 0.1, 0.1), "Piezo buzzer"))
    # back lid
    lid = mesh_tris(C.back_lid()) * np.array([1, 1, -1]) + np.array([0, 0, C.DEPTH + 3 * gap + C.BACK])
    parts.append((lid, (0.37, 0.90, 0.69), "Back lid (printed)"))

    allp = []
    for polys, rgb, label in parts:
        polys = [np.asarray(p)[:, [0, 2, 1]] for p in polys]  # show depth as y
        ax.add_collection3d(Poly3DCollection(polys, facecolors=shade(polys, rgb), edgecolors="none"))
        allp.extend(polys)
        if label:
            c = np.mean(np.vstack(polys), axis=0)
            ax.text(c[0], c[1], np.max(np.vstack(polys)[:, 2]) + 6, label, fontsize=9, ha="center")
    pts = np.vstack(allp)
    mn, mx = pts.min(0), pts.max(0)
    c, r = (mn + mx) / 2, (mx - mn).max() / 2
    ax.set_xlim(c[0] - r, c[0] + r); ax.set_ylim(c[1] - r, c[1] + r); ax.set_zlim(c[2] - r * 0.6, c[2] + r * 0.6)
    ax.view_init(18, -28)
    ax.set_box_aspect((1, 1, 0.6))
    ax.set_axis_off()
    ax.set_title("Desk Buddy - exploded assembly (front at left, back lid at right)")
    plt.tight_layout()
    plt.savefig(out_png, dpi=120)
    print("wrote", os.path.normpath(out_png))


if __name__ == "__main__":
    front_view(os.path.join(img_dir, "screen-weather.png"), os.path.join(img_dir, "render-front.png"))
    exploded(os.path.join(img_dir, "render-exploded.png"))
