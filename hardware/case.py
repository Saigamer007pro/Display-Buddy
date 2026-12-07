"""Display Buddy case - parametric CAD source.

Makes three 3D-printable parts in hardware/stl/:
  case_front.stl  front shell: screen window, knob hole, USB-C slot, screw posts
  case_back.stl   back lid: press-fit lip, 2 screws, vents, buzzer holes
  stand.stl       desk stand that tilts it back ~15 degrees

Run:   pip install manifold3d numpy
       python hardware/case.py

!! Screen modules differ a little between sellers. Measure yours with a
!! ruler/calipers and update MOD_* and WIN_* below before printing.
Units: mm. Print in PLA/PETG, 0.2 mm layers, front shell face-down.
"""
import os
import struct
import numpy as np
from manifold3d import Manifold

# ---------------- measurements (edit these) ----------------
MOD_W, MOD_H, MOD_T = 99.0, 62.0, 8.0   # screen module board (incl. glass)
WIN_W, WIN_H = 75.0, 50.0                # visible window cut in the front
WIN_DX, WIN_DY = 0.0, 0.0                # window offset from module centre
KNOB_AREA = 24.0                         # extra width on the right for the knob
KNOB_HOLE = 7.4                          # EC11 thread is 7 mm
USB_W, USB_H = 22.0, 7.0                 # USB-C slot in the left wall (fits both ports)
BOARD_Z = 19.0                           # depth of the ESP32 board (components face the back)

WALL = 2.4       # side walls
FRONT = 2.0      # front plate
BACK = 2.4       # back lid
DEPTH = 30.0     # total depth front-to-back (fits the S3 board behind the screen)
GAP = 0.4        # print tolerance around the module
SCREW_D = 2.6    # hole for M3 self-tapping screws (use 3.4 in the lid)
SEG = 48

IN_W = MOD_W + 2 * GAP + KNOB_AREA
IN_H = MOD_H + 2 * GAP
OUT_W = IN_W + 2 * WALL
OUT_H = IN_H + 2 * WALL
SHELL_D = DEPTH - BACK


def box(w, h, d, x=0.0, y=0.0, z=0.0):
    """Axis-aligned box with its min corner at (x, y, z)."""
    return Manifold.cube([w, h, d]).translate([x, y, z])


def cyl(r, d, x, y, z=0.0):
    return Manifold.cylinder(d, r, r, SEG).translate([x, y, z])


def rounded_box(w, h, d, r, x=0.0, y=0.0, z=0.0):
    """Box with rounded vertical edges."""
    core = box(w - 2 * r, h, d, r, 0, 0) + box(w, h - 2 * r, d, 0, r, 0)
    for cx in (r, w - r):
        for cy in (r, h - r):
            core += cyl(r, d, cx, cy)
    return core.translate([x, y, z])


# Positions (x right, y up, z = depth; z=0 is the front face)
MOD_X = WALL + GAP                       # module's left edge
MOD_CX = MOD_X + MOD_W / 2
MOD_CY = OUT_H / 2
KNOB_X = WALL + MOD_W + 2 * GAP + KNOB_AREA / 2
POSTS = [(KNOB_X, WALL + 6.0), (KNOB_X, OUT_H - WALL - 6.0)]  # in the knob column, clear of the screen
USB_Z = BOARD_Z + 1.6 + 1.6              # centre height of the USB-C ports


def front_shell():
    outer = rounded_box(OUT_W, OUT_H, SHELL_D, 4.0)
    cavity = box(IN_W, IN_H, SHELL_D, WALL, WALL, FRONT)
    shell = outer - cavity
    # screen window
    shell -= box(WIN_W, WIN_H, FRONT + 2, MOD_CX + WIN_DX - WIN_W / 2, MOD_CY + WIN_DY - WIN_H / 2, -1)
    # knob hole
    shell -= cyl(KNOB_HOLE / 2, FRONT + 2, KNOB_X, OUT_H / 2, -1)
    # USB-C slot in the left wall, lined up with the ESP32 board's USB ports
    shell -= box(WALL + 2, USB_W, USB_H, -1, OUT_H / 2 - USB_W / 2, USB_Z - USB_H / 2)
    # little ribs that stop the module sliding back (it's held by the lid lip too)
    rib_z = FRONT + MOD_T
    for y in (WALL, OUT_H - WALL - 1.2):
        shell += box(10, 1.2, 1.2, MOD_CX - 5, y, rib_z)
    # screw posts
    for (x, y) in POSTS:
        post = cyl(3.2, SHELL_D - FRONT, x, y, FRONT)
        hole = cyl(SCREW_D / 2, SHELL_D, x, y, FRONT + 4)
        shell = shell + post - hole
    # the knob itself sits on its own nut, keep the area right behind the hole clear
    shell -= cyl(6.5, 12, KNOB_X, OUT_H / 2, FRONT)
    return shell


def back_lid():
    lid = rounded_box(OUT_W, OUT_H, BACK, 4.0)
    # press-fit lip that goes inside the shell
    t = 0.3
    lip = box(IN_W - 2 * t, IN_H - 2 * t, 3.0, WALL + t, WALL + t, -3.0)
    lip -= box(IN_W - 2 * t - 2.4, IN_H - 2 * t - 2.4, 3.2, WALL + t + 1.2, WALL + t + 1.2, -3.1)
    for (x, y) in POSTS:   # notch the lip around the posts
        lip -= cyl(4.0, 4, x, y, -3.5)
    lid += lip
    for (x, y) in POSTS:
        lid -= cyl(3.4 / 2, BACK + 8, x, y, -4)
    # vents
    for i in range(6):
        lid -= rounded_box(30, 2.4, BACK + 2, 1.1, MOD_CX - 15, OUT_H / 2 - 14 + i * 5.6, -1)
    # buzzer holes
    for dx in (-3, 0, 3):
        for dy in (-3, 0, 3):
            lid -= cyl(0.9, BACK + 2, KNOB_X + dx, OUT_H / 2 + dy, -1)
    # flip so it prints flat (outside face down)
    return lid.mirror([0, 0, 1]).translate([0, 0, BACK])


def stand():
    """Wedge cradle: the case sits in it leaning back ~15 degrees."""
    import math
    W = OUT_W * 0.6
    ang = math.radians(15)
    base_d, lip_h, back_h = DEPTH + 18, 6.0, 26.0
    # 2D profile in (depth, height), extruded along width
    from manifold3d import CrossSection
    slot = DEPTH + 0.8
    prof = CrossSection([[
        [0, 0], [base_d, 0], [base_d, back_h * math.cos(ang)],
        [base_d - 4, back_h * math.cos(ang)],
        [6 + slot + lip_h * math.tan(ang), lip_h], [6 + lip_h * math.tan(ang), lip_h], [6, lip_h], [0, lip_h],
    ]])
    body = Manifold.extrude(prof, W)  # profile in XY, extruded along Z
    # carve the slot the case drops into
    slot_cut = Manifold.extrude(CrossSection([[
        [4.5, 3.0], [4.5 + slot, 3.0], [4.5 + slot + 40 * math.tan(ang), 43], [4.5 + 40 * math.tan(ang), 43]]]), W + 2
    ).translate([0, 0, -1])
    body -= slot_cut
    # lay it down: profile depth->x, height->z, width->y
    return body.rotate([90, 0, 0]).translate([0, W, 0])


def write_stl(m, path):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3]
    tris = np.asarray(mesh.tri_verts)
    with open(path, "wb") as f:
        f.write(b"Display Buddy case".ljust(80, b" "))
        f.write(struct.pack("<I", len(tris)))
        for t in tris:
            a, b, c = v[t[0]], v[t[1]], v[t[2]]
            n = np.cross(b - a, c - a)
            ln = np.linalg.norm(n)
            n = n / ln if ln else n
            f.write(struct.pack("<12fH", *n, *a, *b, *c, 0))
    print(f"wrote {os.path.relpath(path)}  ({len(tris)} triangles)")


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")
    os.makedirs(out, exist_ok=True)
    print(f"case outside: {OUT_W:.1f} x {OUT_H:.1f} x {DEPTH:.1f} mm")
    write_stl(front_shell(), os.path.join(out, "case_front.stl"))
    write_stl(back_lid(), os.path.join(out, "case_back.stl"))
    write_stl(stand(), os.path.join(out, "stand.stl"))
