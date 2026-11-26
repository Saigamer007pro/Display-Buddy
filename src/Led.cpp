#include "Led.h"

float hash01(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  return (h & 0xFFFF) / 65535.0f;
}

static int glyphIndex(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c < 32 || c > 127) c = '?';
  return c - 32;
}

int textWidth(const char* s, const PixelFont& f, int scale) {
  int w = 0;
  for (const char* p = s; *p; p++) w += (f.widths[glyphIndex(*p)] + 1) * scale;
  return w > 0 ? w - scale : 0;
}

int drawText(Canvas& g, const char* s, int x, int y, uint32_t rgb, const PixelFont& f, int scale, Align a) {
  int w = textWidth(s, f, scale);
  if (a == Align::Center) x -= w / 2;
  else if (a == Align::Right) x -= w;
  uint16_t col = C565(rgb);
  for (const char* p = s; *p; p++) {
    int gi = glyphIndex(*p);
    int gw = f.widths[gi];
    const uint8_t* rows = f.rows + gi * f.h;
    for (int r = 0; r < f.h; r++) {
      for (int c = 0; c < gw; c++) {
        if (rows[r] & (1 << (gw - 1 - c))) {
          if (scale == 1) g.drawPixel(x + c, y + r, col);
          else g.fillRect(x + c * scale, y + r * scale, scale, scale, col);
        }
      }
    }
    x += (gw + 1) * scale;
  }
  return w;
}

static inline uint16_t swap16(uint16_t v) { return (v >> 8) | (v << 8); }
static inline uint16_t scale565(uint16_t c, int num) {  // num / 256
  int r = ((c >> 11) & 31) * num >> 8, g = ((c >> 5) & 63) * num >> 8, b = (c & 31) * num >> 8;
  return (r << 11) | (g << 5) | b;
}

// Cell layout (4x4 screen pixels per LED):
//   c f f g      f = full colour, c = corner (dimmer, rounds the dot)
//   f f f g      g = gap (faint glow if the LED is lit)
//   c f c g
//   g g g g
void ledPresent(Canvas& lo, LGFX_Sprite& big) {
  const uint16_t* src = (const uint16_t*)lo.getBuffer();
  uint16_t* dst = (uint16_t*)big.getBuffer();
  const uint16_t offFull = swap16(C565(0x1B1B21)), offCorner = swap16(C565(0x111115));
  const int BW = LW * CELL;
  for (int y = 0; y < LH; y++) {
    for (int x = 0; x < LW; x++) {
      uint16_t c = swap16(src[y * LW + x]);
      uint16_t full, corner, gap;
      if (c == 0) {
        full = offFull;
        corner = offCorner;
        gap = 0;
      } else {
        full = swap16(c);
        corner = swap16(scale565(c, 150));
        gap = swap16(scale565(c, 40));
      }
      uint16_t* d = dst + (y * CELL) * BW + x * CELL;
      d[0] = corner; d[1] = full;   d[2] = corner; d[3] = gap;
      d += BW;
      d[0] = full;   d[1] = full;   d[2] = full;   d[3] = gap;
      d += BW;
      d[0] = corner; d[1] = full;   d[2] = corner; d[3] = gap;
      d += BW;
      d[0] = gap;    d[1] = gap;    d[2] = gap;    d[3] = 0;
    }
  }
}
