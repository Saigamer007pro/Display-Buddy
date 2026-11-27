"""Renders hardware/stl/*.stl to docs/images/case-preview.png (needs matplotlib)."""
import os, struct
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection

here = os.path.dirname(os.path.abspath(__file__))

def load(path):
    with open(path, "rb") as f:
        f.read(80)
        n = struct.unpack("<I", f.read(4))[0]
        tris = np.zeros((n, 3, 3))
        for i in range(n):
            d = struct.unpack("<12fH", f.read(50))
            tris[i] = np.array(d[3:12]).reshape(3, 3)
    return tris

parts = [("case_front.stl", "Front shell", (25, -60)), ("case_back.stl", "Back lid", (35, -120)), ("stand.stl", "Stand", (25, -50))]
fig = plt.figure(figsize=(15, 5), facecolor="white")
light = np.array([0.4, -0.5, 0.8]); light /= np.linalg.norm(light)
for k, (name, title, (el, az)) in enumerate(parts):
    t = load(os.path.join(here, "stl", name))
    ax = fig.add_subplot(1, 3, k + 1, projection="3d")
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); n /= (np.linalg.norm(n, axis=1, keepdims=True) + 1e-9)
    shade = 0.35 + 0.65 * np.clip(np.abs(n @ light), 0, 1)
    base = np.array([0.37, 0.90, 0.69])
    ax.add_collection3d(Poly3DCollection(t, facecolors=np.outer(shade, base), edgecolors="none"))
    mn, mx = t.reshape(-1, 3).min(0), t.reshape(-1, 3).max(0)
    c, r = (mn + mx) / 2, (mx - mn).max() / 2
    ax.set_xlim(c[0] - r, c[0] + r); ax.set_ylim(c[1] - r, c[1] + r); ax.set_zlim(c[2] - r, c[2] + r)
    ax.view_init(el, az); ax.set_axis_off(); ax.set_title(title)
plt.tight_layout()
out = os.path.join(here, "..", "docs", "images", "case-preview.png")
plt.savefig(out, dpi=110)
print("wrote", os.path.normpath(out))
