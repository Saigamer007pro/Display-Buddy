// Pixel / LED-matrix look.
//
// Everything is drawn on a small 120 x 80 canvas (one pixel = one "LED").
// ledPresent() then blows each pixel up into a round glowing 4x4 dot on the
// real 480 x 320 screen, with dim unlit dots in between, so the whole thing
// looks like an LED matrix.
#pragma once
#include "Display.h"
#include "PixelFont.h"

constexpr int LW = 120, LH = 80, CELL = 4;
constexpr int FLOOR_LED = 78;  // row the blob stands on
using Canvas = LGFX_Sprite;

enum class Align : uint8_t { Left, Center, Right };

// LED palette (bright, like a real matrix)
namespace Pal {
constexpr uint32_t WHITE = 0xF4F1EA;
constexpr uint32_t DIM = 0x9494A8;
constexpr uint32_t FAINT = 0x2C2C36;
constexpr uint32_t BLUE = 0x3F7BFF;
constexpr uint32_t PINK = 0xFF4F8B;
constexpr uint32_t YELLOW = 0xFFC23D;
constexpr uint32_t GREEN = 0x39E58C;
constexpr uint32_t ORANGE = 0xFF8A3D;
constexpr uint32_t CYAN = 0x3DE0FF;
constexpr uint32_t PURPLE = 0xB86BFF;
constexpr uint32_t RED = 0xFF4B3D;
}  // namespace Pal

int textWidth(const char* s, const PixelFont& f = FONT_BIG, int scale = 1);
// y = top of the text. Lowercase is shown as uppercase. '`' = degree sign.
int drawText(Canvas& g, const char* s, int x, int y, uint32_t rgb, const PixelFont& f = FONT_BIG,
             int scale = 1, Align a = Align::Left);
void ledPresent(Canvas& lo, LGFX_Sprite& big);

// Stable pseudo-random noise for textures.
float hash01(int x, int y);
inline uint16_t px(uint32_t rgb) { return C565(rgb); }
