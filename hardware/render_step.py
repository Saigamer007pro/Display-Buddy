"""Renders hardware/step/desk_buddy_assembly.step (back lid hidden) to docs/images/assembly-step.png."""
import os, numpy as np, cadquery as cq
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
here = os.path.dirname(os.path.abspath(__file__))
asm = cq.importers.importStep(os.path.join(here, "step", "desk_buddy_assembly.step"))
lid = cq.importers.importStep(os.path.join(here, "step", "case_back.step")).val()
fig = plt.figure(figsize=(12, 8), facecolor="white"); ax = fig.add_subplot(111, projection="3d")
light = np.array([0.4, 0.5, -0.75]); light /= np.linalg.norm(light)
allv = []; polys = []; cols = []
for s in asm.solids().vals():
    bb = s.BoundingBox()
    if bb.xmin > 140: continue                                   # stand
    if abs(s.Volume() - lid.Volume()) < 1 and bb.zmin > 20: continue  # hide lid to see inside
    v, t = s.tessellate(0.3, 0.5)
    if not t: continue
    V = np.array([[p.x, p.y, p.z] for p in v]); T = V[np.array(t)]
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= (np.linalg.norm(n, axis=1, keepdims=True) + 1e-9)
    # colour by role (size/position heuristics)
    if bb.xlen > 120: base = (0.37, 0.90, 0.69)
    elif bb.zmin >= 18.9 and bb.zlen < 2 and bb.xlen > 60: base = (0.1, 0.2, 0.55)
    elif bb.xlen > 80 and bb.zmax < 7.5: base = (0.12, 0.12, 0.14)
    elif bb.xlen > 90: base = (0.7, 0.15, 0.15)
    else: base = (0.72, 0.72, 0.75)
    shade = 0.35 + 0.65 * np.abs(n @ light)
    polys.append(T[:, :, [0, 2, 1]]); cols.append(np.outer(shade, base))
    allv.append(V)
ax.add_collection3d(Poly3DCollection(np.concatenate(polys), facecolors=np.concatenate(cols), edgecolors="none"))
P = np.vstack(allv)[:, [0, 2, 1]]; mn, mx = P.min(0), P.max(0); c = (mn + mx) / 2; r = (mx - mn).max() / 2
ax.set_xlim(c[0]-r, c[0]+r); ax.set_ylim(c[1]-r, c[1]+r); ax.set_zlim(c[2]-r*0.6, c[2]+r*0.6)
ax.set_box_aspect((1, 1, 0.6)); ax.view_init(28, 120); ax.set_axis_off()
ax.set_title("Desk Buddy full assembly (STEP) - back lid hidden to show the electronics")
plt.tight_layout(); out = os.path.join(here, "..", "docs", "images", "assembly-step.png"); plt.savefig(out, dpi=120); print("wrote", out)
