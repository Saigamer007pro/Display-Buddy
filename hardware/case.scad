// Display Buddy case - editable OpenSCAD source (https://openscad.org)
//
// Open in OpenSCAD, change the measurements below, press F6 to render,
// then File > Export > STL. Pick which part to export with PART.
//
// !! Screen modules differ a little between sellers. Measure yours with a
// !! ruler/calipers and update MOD_* and WIN_* before printing.
// Units: mm. Same design as hardware/case.py.

PART = "all";   // "front", "back", "stand" or "all"

// ---------------- measurements (edit these) ----------------
MOD_W = 99;  MOD_H = 62;  MOD_T = 8;   // screen module board (incl. glass)
WIN_W = 75;  WIN_H = 50;              // visible window in the front
WIN_DX = 0;  WIN_DY = 0;              // window offset from module centre
KNOB_AREA = 24;                       // extra width on the right for the knob
KNOB_HOLE = 7.4;                      // EC11 thread is 7 mm
USB_W = 22;  USB_H = 7;               // USB-C slot in the left wall (fits both ports)
BOARD_Z = 19;                         // depth of the ESP32 board

WALL = 2.4;     // side walls
FRONT = 2.0;    // front plate
BACK = 2.4;     // back lid
DEPTH = 30;     // total depth front-to-back
GAP = 0.4;      // print tolerance around the module
SCREW_D = 2.6;  // hole for M3 self-tapping screws (3.4 in the lid)
$fn = 48;

// ---------------- derived ----------------
IN_W = MOD_W + 2 * GAP + KNOB_AREA;
IN_H = MOD_H + 2 * GAP;
OUT_W = IN_W + 2 * WALL;
OUT_H = IN_H + 2 * WALL;
SHELL_D = DEPTH - BACK;
MOD_X = WALL + GAP;
MOD_CX = MOD_X + MOD_W / 2;
MOD_CY = OUT_H / 2;
KNOB_X = WALL + MOD_W + 2 * GAP + KNOB_AREA / 2;
POSTS = [[KNOB_X, WALL + 6], [KNOB_X, OUT_H - WALL - 6]];
USB_Z = BOARD_Z + 3.2;   // centre height of the USB-C ports

module rounded_box(w, h, d, r) {
    hull() for (x = [r, w - r], y = [r, h - r]) translate([x, y, 0]) cylinder(r = r, h = d);
}

// x = right, y = up, z = depth (z = 0 is the front face)
module front_shell() {
    difference() {
        union() {
            difference() {
                rounded_box(OUT_W, OUT_H, SHELL_D, 4);
                translate([WALL, WALL, FRONT]) cube([IN_W, IN_H, SHELL_D]);
            }
            // ribs that stop the screen sliding back
            for (y = [WALL, OUT_H - WALL - 1.2]) translate([MOD_CX - 5, y, FRONT + MOD_T]) cube([10, 1.2, 1.2]);
            // screw posts
            for (p = POSTS) translate([p[0], p[1], FRONT]) cylinder(r = 3.2, h = SHELL_D - FRONT);
        }
        // screen window
        translate([MOD_CX + WIN_DX - WIN_W / 2, MOD_CY + WIN_DY - WIN_H / 2, -1]) cube([WIN_W, WIN_H, FRONT + 2]);
        // knob hole + clearance behind it
        translate([KNOB_X, OUT_H / 2, -1]) cylinder(d = KNOB_HOLE, h = FRONT + 2);
        translate([KNOB_X, OUT_H / 2, FRONT]) cylinder(r = 6.5, h = 12);
        // USB-C slot in the left wall, lined up with the ESP32 board
        translate([-1, OUT_H / 2 - USB_W / 2, USB_Z - USB_H / 2]) cube([WALL + 2, USB_W, USB_H]);
        // screw holes
        for (p = POSTS) translate([p[0], p[1], FRONT + 4]) cylinder(d = SCREW_D, h = SHELL_D);
    }
}

module back_lid() {
    t = 0.3;
    // modelled outside-face-down so it prints flat
    difference() {
        union() {
            rounded_box(OUT_W, OUT_H, BACK, 4);
            // press-fit lip
            translate([0, 0, BACK]) difference() {
                translate([WALL + t, WALL + t, 0]) cube([IN_W - 2 * t, IN_H - 2 * t, 3]);
                translate([WALL + t + 1.2, WALL + t + 1.2, -0.1]) cube([IN_W - 2 * t - 2.4, IN_H - 2 * t - 2.4, 3.2]);
                for (p = POSTS) translate([p[0], p[1], -0.5]) cylinder(r = 4, h = 4);
            }
        }
        for (p = POSTS) translate([p[0], p[1], -1]) cylinder(d = 3.4, h = BACK + 8);
        // vents
        for (i = [0:5]) translate([MOD_CX - 15, OUT_H / 2 - 14 + i * 5.6, -1])
            hull() { translate([1.2, 1.2, 0]) cylinder(r = 1.1, h = BACK + 2); translate([28.8, 1.2, 0]) cylinder(r = 1.1, h = BACK + 2); }
        // buzzer holes
        for (dx = [-3, 0, 3], dy = [-3, 0, 3]) translate([KNOB_X + dx, OUT_H / 2 + dy, -1]) cylinder(r = 0.9, h = BACK + 2);
    }
}

module stand() {
    // wedge cradle: the case leans back ~15 degrees
    ang = 15;
    W = OUT_W * 0.6;
    base_d = DEPTH + 18;  lip_h = 6;  back_h = 26;
    slot = DEPTH + 0.8;
    rotate([90, 0, 0]) translate([0, 0, -W]) difference() {
        linear_extrude(W) polygon([
            [0, 0], [base_d, 0], [base_d, back_h * cos(ang)], [base_d - 4, back_h * cos(ang)],
            [6 + slot + lip_h * tan(ang), lip_h], [6 + lip_h * tan(ang), lip_h], [6, lip_h], [0, lip_h]]);
        translate([0, 0, -1]) linear_extrude(W + 2) polygon([
            [4.5, 3], [4.5 + slot, 3], [4.5 + slot + 40 * tan(ang), 43], [4.5 + 40 * tan(ang), 43]]);
    }
}

if (PART == "front") front_shell();
else if (PART == "back") back_lid();
else if (PART == "stand") stand();
else {
    front_shell();
    translate([0, OUT_H + 15, 0]) back_lid();
    translate([OUT_W + 15, 0, 0]) stand();
}
