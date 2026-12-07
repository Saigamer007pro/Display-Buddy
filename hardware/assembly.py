"""Desk Buddy - full 3D assembly (case + electronics) as STEP files.

Outputs (hardware/step/):
  desk_buddy_assembly.step   everything in place, with colours
  case_front.step, case_back.step, stand.step
  esp32_s3_devkit.step, screen_3.5in.step, ec11_encoder.step

Part models:
  - ESP32-S3-WROOM-1 module: official Espressif model (hardware/parts, CC-BY-SA 4.0)
  - 12 mm piezo buzzer: official KiCad model (hardware/parts, CC-BY-SA 4.0)
  - Dev board PCB/headers/USB-C, 3.5" screen module and EC11 encoder: modelled
    here from typical datasheet dimensions (simplified, not exact).

Run:  pip install cadquery
      python hardware/assembly.py
Same measurements as hardware/case.py (imported from it).
"""
import math
import os

import cadquery as cq

here = os.path.dirname(os.path.abspath(__file__))
import importlib.util
_spec = importlib.util.spec_from_file_location("case_params", os.path.join(here, "case.py"))
C = importlib.util.module_from_spec(_spec)
# case.py needs manifold3d only when run as a script; read its constants by executing it
# with a stub so this file only depends on cadquery.
import sys, types
if "manifold3d" not in sys.modules:
    try:
        import manifold3d  # noqa: F401
    except ImportError:
        stub = types.ModuleType("manifold3d")
        stub.Manifold = object
        stub.CrossSection = object
        sys.modules["manifold3d"] = stub
_spec.loader.exec_module(C)

OUT = os.path.join(here, "step")
PARTS = os.path.join(here, "parts")


def box(w, h, d, x=0.0, y=0.0, z=0.0):
    return cq.Workplane("XY").box(w, h, d, centered=False).translate((x, y, z))


def cyl(r, d, x, y, z=0.0):
    return cq.Workplane("XY").circle(r).extrude(d).translate((x, y, z))


def rounded_box(w, h, d, r, x=0.0, y=0.0, z=0.0):
    return (cq.Workplane("XY").rect(w, h, centered=False).extrude(d)
            .edges("|Z").fillet(r).translate((x, y, z)))


# ------------------------------------------------------------------ case
def front_shell():
    s = rounded_box(C.OUT_W, C.OUT_H, C.SHELL_D, 4.0)
    s = s.cut(box(C.IN_W, C.IN_H, C.SHELL_D, C.WALL, C.WALL, C.FRONT))
    for y in (C.WALL, C.OUT_H - C.WALL - 1.2):
        s = s.union(box(10, 1.2, 1.2, C.MOD_CX - 5, y, C.FRONT + C.MOD_T))
    for (x, y) in C.POSTS:
        s = s.union(cyl(3.2, C.SHELL_D - C.FRONT, x, y, C.FRONT))
    s = s.cut(box(C.WIN_W, C.WIN_H, C.FRONT + 2, C.MOD_CX + C.WIN_DX - C.WIN_W / 2,
                  C.MOD_CY + C.WIN_DY - C.WIN_H / 2, -1))
    s = s.cut(cyl(C.KNOB_HOLE / 2, C.FRONT + 2, C.KNOB_X, C.OUT_H / 2, -1))
    s = s.cut(cyl(6.5, 12, C.KNOB_X, C.OUT_H / 2, C.FRONT))
    s = s.cut(box(C.WALL + 2, C.USB_W, C.USB_H, -1, C.OUT_H / 2 - C.USB_W / 2, C.USB_Z - C.USB_H / 2))
    for (x, y) in C.POSTS:
        s = s.cut(cyl(C.SCREW_D / 2, C.SHELL_D, x, y, C.FRONT + 4))
    return s


def back_lid():
    """Positioned closing the back of the shell (outside face at z = DEPTH)."""
    t = 0.3
    lid = rounded_box(C.OUT_W, C.OUT_H, C.BACK, 4.0, 0, 0, C.SHELL_D)
    lip = box(C.IN_W - 2 * t, C.IN_H - 2 * t, 3.0, C.WALL + t, C.WALL + t, C.SHELL_D - 3.0)
    lip = lip.cut(box(C.IN_W - 2 * t - 2.4, C.IN_H - 2 * t - 2.4, 3.2, C.WALL + t + 1.2, C.WALL + t + 1.2, C.SHELL_D - 3.1))
    for (x, y) in C.POSTS:
        lip = lip.cut(cyl(4.0, 4, x, y, C.SHELL_D - 3.5))
    lid = lid.union(lip)
    for (x, y) in C.POSTS:
        lid = lid.cut(cyl(1.7, C.BACK + 8, x, y, C.SHELL_D - 4))
    for i in range(6):
        lid = lid.cut(rounded_box(30, 2.4, C.BACK + 2, 1.1, C.MOD_CX - 15, C.OUT_H / 2 - 14 + i * 5.6, C.SHELL_D - 1))
    for dx in (-3, 0, 3):
        for dy in (-3, 0, 3):
            lid = lid.cut(cyl(0.9, C.BACK + 2, C.KNOB_X + dx, C.OUT_H / 2 + dy, C.SHELL_D - 1))
    return lid


def stand():
    ang = math.radians(15)
    W = C.OUT_W * 0.6
    base_d, lip_h, back_h = C.DEPTH + 18, 6.0, 26.0
    slot = C.DEPTH + 0.8
    prof = [(0, 0), (base_d, 0), (base_d, back_h * math.cos(ang)), (base_d - 4, back_h * math.cos(ang)),
            (6 + slot + lip_h * math.tan(ang), lip_h), (6 + lip_h * math.tan(ang), lip_h), (6, lip_h), (0, lip_h)]
    body = cq.Workplane("XZ").polyline(prof).close().extrude(-W)
    cut = [(4.5, 3), (4.5 + slot, 3), (4.5 + slot + 40 * math.tan(ang), 43), (4.5 + 40 * math.tan(ang), 43)]
    body = body.cut(cq.Workplane("XZ").polyline(cut).close().extrude(-(W + 2)).translate((0, -1, 0)))
    return body


# ------------------------------------------------------------------ electronics
def esp32_devkit():
    """ESP32-S3 DevKitC-style board, 69 x 25.4 mm. Origin: PCB bottom-left corner,
    components on +Z, header pins toward -Z, USB-C ports at the x=0 end."""
    L, W, T = 69.0, 25.4, 1.6
    pcb = box(L, W, T)
    parts = [("pcb", pcb, "darkblue")]
    # official Espressif module, placed at the far end (antenna overhanging the edge)
    mod = cq.importers.importStep(os.path.join(PARTS, "ESP32-S3-WROOM-1.step"))
    bb = mod.val().BoundingBox()
    mod = mod.translate((-bb.xmin, -bb.ymin, -bb.zmin))
    bb = mod.val().BoundingBox()
    if bb.xlen < bb.ylen:  # lay the antenna along +X
        mod = mod.rotate((0, 0, 0), (0, 0, 1), 90)
        bb = mod.val().BoundingBox()
        mod = mod.translate((-bb.xmin, -bb.ymin, 0))
        bb = mod.val().BoundingBox()
    mod = mod.translate((L - bb.xlen + 2.0, (W - bb.ylen) / 2, T))
    parts.append(("esp32_s3_wroom_1", mod, "silver"))
    # two USB-C ports at the x=0 end
    for yc in (W / 2 - 6.5, W / 2 + 6.5):
        usb = cq.Workplane("YZ").rect(8.94, 3.26).extrude(7.35).edges("|X").fillet(1.2)
        parts.append(("usb_c", usb.translate((-1.0, yc, T + 1.63)), "gray"))
    # boot / reset buttons and a few small parts
    parts.append(("buttons", box(3.5, 6, 2, 12, 2, T).union(box(3.5, 6, 2, 12, W - 8, T)), "black"))
    parts.append(("ldo", box(3, 3, 1.1, 20, W / 2 - 1.5, T), "black"))
    # 2 x 22 pin headers underneath
    for y0 in (0.0, W - 2.54):
        hdr = box(22 * 2.54, 2.54, 2.5, 7.5, y0, -2.5)
        pins = None
        for i in range(22):
            p = box(0.64, 0.64, 8.5, 7.5 + 1.27 - 0.32 + i * 2.54, y0 + 1.27 - 0.32, -8.5 + 0.0)
            pins = p if pins is None else pins.union(p)
        parts.append(("header", hdr, "black"))
        parts.append(("pins", pins, "gold"))
    return parts


def screen_module():
    """3.5in 320x480 SPI capacitive module. Origin: PCB bottom-left; glass toward -Z."""
    L, W, T = C.MOD_W, C.MOD_H, 1.6
    glass_w, glass_h, glass_t = 85.5, 55.5, 3.3  # LCD + touch glass
    parts = [("pcb", box(L, W, T, 0, 0, glass_t), "red")]
    gx, gy = (L - glass_w) / 2 + C.WIN_DX, (W - glass_h) / 2 + C.WIN_DY
    parts.append(("lcd_glass", box(glass_w, glass_h, glass_t, gx, gy, 0), "black"))
    parts.append(("active_area", box(C.WIN_W - 1.6, C.WIN_H - 0.9, 0.05,
                                     (L - (C.WIN_W - 1.6)) / 2, (W - (C.WIN_H - 0.9)) / 2, -0.05), "royalblue"))
    # 14-pin header on the back, short edge
    parts.append(("header", box(2.54, 14 * 2.54, 2.5, L - 4.5, (W - 14 * 2.54) / 2, glass_t + T), "black"))
    # FPC tail / chips behind the glass
    parts.append(("ic", box(10, 6, 1.2, 20, W / 2 - 3, glass_t + T), "black"))
    return parts


def ec11_encoder():
    """EC11 with switch. Origin: centre of the shaft at the bushing face; shaft toward -Z."""
    body = box(12.4, 11.8, 6.5, -6.2, -5.9, 2.0)  # behind the panel
    bush = cyl(3.5, 7.0, 0, 0, -5.0)               # M7 thread, through the panel
    shaft = cyl(3.0, 15.0, 0, 0, -20.0)
    shaft = shaft.cut(box(6, 1.5, 8, -3, 1.5, -20.0))  # D-flat
    pins = None
    for x in (-2.5, 0, 2.5):
        p = box(0.8, 0.3, 5, x - 0.4, -5.9 - 0.3 - 1, 8.5)
        pins = p if pins is None else pins.union(p)
    for x in (-2.5, 2.5):
        pins = pins.union(box(0.8, 0.3, 5, x - 0.4, 5.9 + 1, 8.5))
    nut = cyl(5.0, 2.0, 0, 0, -2.0 - C.FRONT).cut(cyl(3.5, 2.0, 0, 0, -2.0 - C.FRONT))
    knob = cyl(7.5, 13.0, 0, 0, -18.0 - 0.0).cut(cyl(3.0, 9.0, 0, 0, -9.0))
    return [("body", body, "gray"), ("bushing", bush, "silver"), ("shaft", shaft, "silver"),
            ("pins", pins, "silver"), ("nut", nut, "silver"), ("knob", knob, "white")]


def buzzer():
    m = cq.importers.importStep(os.path.join(PARTS, "Buzzer_12x9.5RM7.6.step"))
    bb = m.val().BoundingBox()
    return m.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))


# ------------------------------------------------------------------ assemble
COLORS = {"darkblue": (0.05, 0.15, 0.45), "silver": (0.78, 0.78, 0.8), "gray": (0.55, 0.56, 0.6),
          "black": (0.08, 0.08, 0.09), "gold": (0.85, 0.7, 0.25), "red": (0.75, 0.12, 0.12),
          "royalblue": (0.25, 0.41, 0.88), "white": (0.93, 0.93, 0.93)}


def col(name):
    return cq.Color(*COLORS[name])


def group(name, parts, loc):
    a = cq.Assembly(name=name)
    for i, (n, shape, c) in enumerate(parts):
        a.add(shape, name=f"{n}_{i}", color=col(c))
    return a, loc


def main():
    os.makedirs(OUT, exist_ok=True)
    mint = cq.Color(0.37, 0.90, 0.69)
    fs, bl, st = front_shell(), back_lid(), stand()
    esp, scr, enc, buz = esp32_devkit(), screen_module(), ec11_encoder(), buzzer()

    asm = cq.Assembly(name="desk_buddy")
    asm.add(fs, name="case_front", color=mint)
    asm.add(bl, name="case_back", color=mint)
    # screen: glass touching the inside of the front plate
    s_asm, _ = group("screen_3_5in", scr, None)
    asm.add(s_asm, loc=cq.Location((C.MOD_X, C.WALL + C.GAP, C.FRONT)))
    # encoder: bushing through the knob hole
    e_asm, _ = group("ec11_encoder", enc, None)
    asm.add(e_asm, loc=cq.Location((C.KNOB_X, C.OUT_H / 2, C.FRONT)))
    # ESP32 board behind the screen, USB-C ports at the left wall slot
    d_asm, _ = group("esp32_s3_devkit", esp, None)
    asm.add(d_asm, loc=cq.Location((C.WALL + 0.6, C.OUT_H / 2 - 25.4 / 2, C.BOARD_Z)))
    # buzzer on the back lid, under the sound holes
    asm.add(buz, name="buzzer_12mm", color=col("black"),
            loc=cq.Location((C.KNOB_X, C.OUT_H / 2, C.SHELL_D), (1, 0, 0), 180))
    # stand beside the device so it doesn't overlap
    asm.add(st, name="stand", color=mint, loc=cq.Location((C.OUT_W + 20, 0, 0)))

    asm.save(os.path.join(OUT, "desk_buddy_assembly.step"))
    print("wrote step/desk_buddy_assembly.step")
    for name, shape in (("case_front", fs), ("case_back", bl), ("stand", st), ("buzzer_12mm", buz)):
        cq.exporters.export(shape, os.path.join(OUT, f"{name}.step"))
    for name, parts in (("esp32_s3_devkit", esp), ("screen_3.5in", scr), ("ec11_encoder", enc)):
        a, _ = group(name, parts, None)
        a.save(os.path.join(OUT, f"{name}.step"))
    print("wrote part STEPs:", sorted(os.listdir(OUT)))


if __name__ == "__main__":
    main()
