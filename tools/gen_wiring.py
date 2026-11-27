"""Draws docs/images/wiring.svg from the pin table below.
Run:  python tools/gen_wiring.py   (keep it in sync with src/config.h)
"""
import os

SCREEN = [  # (screen pin, esp32 pin, wire colour)
    ("VCC", "3V3", "#e53935"), ("GND", "GND", "#222222"), ("CS", "GPIO10", "#fb8c00"),
    ("RESET", "GPIO14", "#8e24aa"), ("DC/RS", "GPIO9", "#43a047"), ("SDI/MOSI", "GPIO11", "#1e88e5"),
    ("SCK", "GPIO12", "#fdd835"), ("LED", "GPIO21", "#00acc1"), ("SDO/MISO", "GPIO13", "#6d4c41"),
    ("CTP_SCL", "GPIO18", "#f06292"), ("CTP_RST", "GPIO16", "#7cb342"), ("CTP_SDA", "GPIO8", "#5c6bc0"),
    ("CTP_INT", "GPIO17", "#ff7043"),
]
RIGHT = [  # (part, pin, esp32 pin, colour)
    ("Encoder", "A (CLK)", "GPIO4", "#1e88e5"), ("Encoder", "B (DT)", "GPIO5", "#43a047"),
    ("Encoder", "SW", "GPIO6", "#fb8c00"), ("Encoder", "C + SW2", "GND", "#222222"),
    ("Buzzer", "+", "GPIO7", "#e53935"), ("Buzzer", "-", "GND", "#222222"),
]

W, H = 1100, 640
ROW = 34
out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Verdana, sans-serif">',
       f'<rect width="{W}" height="{H}" fill="#ffffff"/>',
       '<text x="550" y="38" text-anchor="middle" font-size="22" font-weight="bold" fill="#111">Display Buddy wiring</text>']

# screen module (left)
sx, sy = 40, 80
out.append(f'<rect x="{sx}" y="{sy}" width="230" height="{len(SCREEN) * ROW + 40}" rx="10" fill="#263238"/>')
out.append(f'<text x="{sx + 115}" y="{sy + 24}" text-anchor="middle" font-size="14" fill="#fff" font-weight="bold">3.5" ST7796S + FT6336U</text>')
# esp32 (middle)
ex, ey = 470, 80
ESP_PINS = []
for _, p, _ in SCREEN:
    if p not in ESP_PINS: ESP_PINS.append(p)
for _, _, p, _ in RIGHT:
    if p not in ESP_PINS: ESP_PINS.append(p)
out.append(f'<rect x="{ex}" y="{ey}" width="180" height="{len(ESP_PINS) * 28 + 50}" rx="10" fill="#0d47a1"/>')
out.append(f'<text x="{ex + 90}" y="{ey + 24}" text-anchor="middle" font-size="14" fill="#fff" font-weight="bold">ESP32-S3 N16R8</text>')
esp_y = {}
for i, p in enumerate(ESP_PINS):
    y = ey + 50 + i * 28
    esp_y[p] = y
    out.append(f'<text x="{ex + 90}" y="{y + 4}" text-anchor="middle" font-size="12" fill="#fff">{p}</text>')
    out.append(f'<circle cx="{ex}" cy="{y}" r="4" fill="#ffd54f"/><circle cx="{ex + 180}" cy="{y}" r="4" fill="#ffd54f"/>')

for i, (sp, ep, col) in enumerate(SCREEN):
    y = sy + 50 + i * ROW
    out.append(f'<text x="{sx + 216}" y="{y + 4}" text-anchor="end" font-size="12" fill="#fff">{sp}</text>')
    out.append(f'<circle cx="{sx + 230}" cy="{y}" r="4" fill="#ffd54f"/>')
    ty = esp_y[ep]
    out.append(f'<path d="M{sx + 230},{y} C{sx + 350},{y} {ex - 130},{ty} {ex},{ty}" stroke="{col}" stroke-width="3" fill="none"/>')

# right side parts
rx = 860
groups = {}
for part, pin, ep, col in RIGHT:
    groups.setdefault(part, []).append((pin, ep, col))
gy = 110
for part, pins in groups.items():
    h = len(pins) * ROW + 40
    out.append(f'<rect x="{rx}" y="{gy}" width="215" height="{h}" rx="10" fill="#37474f"/>')
    out.append(f'<text x="{rx + 107}" y="{gy + 24}" text-anchor="middle" font-size="14" fill="#fff" font-weight="bold">{"EC11 rotary encoder" if part == "Encoder" else "Passive buzzer"}</text>')
    for i, (pin, ep, col) in enumerate(pins):
        y = gy + 50 + i * ROW
        out.append(f'<text x="{rx + 14}" y="{y + 4}" font-size="12" fill="#fff">{pin}</text>')
        out.append(f'<circle cx="{rx}" cy="{y}" r="4" fill="#ffd54f"/>')
        ty = esp_y[ep]
        out.append(f'<path d="M{rx},{y} C{rx - 110},{y} {ex + 290},{ty} {ex + 180},{ty}" stroke="{col}" stroke-width="3" fill="none"/>')
    gy += h + 40

out.append(f'<text x="550" y="{H - 18}" text-anchor="middle" font-size="12" fill="#555">Pins match src/config.h. All GND pins go to a common ground. Leave the SD card pins on the screen unconnected.</text>')
out.append('</svg>')

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
path = os.path.join(root, 'docs', 'images', 'wiring.svg')
with open(path, 'w') as f:
    f.write('\n'.join(out))
print('wrote', path)
