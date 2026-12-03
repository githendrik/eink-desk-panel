// Host-side EPD primitives shared by the simulators (sim42.cpp, sim579.cpp).
//
// Draws into a 1-byte-per-pixel framebuffer (0 = ink). Text goes through the
// real U8g2_for_Adafruit_GFX renderer with the same size -> font table as the
// device (lib/EPD_GUI/EPD_utf8_fonts.h), so text is pixel-exact.
//
// Define SIM_W / SIM_H before including.
#ifndef SIM_EPD_H
#define SIM_EPD_H

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <string>

// ---- Arduino shims --------------------------------------------------------
struct String : std::string {
  String() {}
  String(const char* s) : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  explicit String(int v) : std::string(std::to_string(v)) {}
  const char* c_str() const { return std::string::c_str(); }
  size_t length() const { return std::string::length(); }
};
inline String operator+(const String& a, const String& b) { return String(static_cast<const std::string&>(a) + static_cast<const std::string&>(b)); }
inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const char* a, const String& b) { return String(a + static_cast<const std::string&>(b)); }
#define PROGMEM

#include "EPD_GUI.h"          // the real header (prototypes, colours, font sizes)
#include "EPD_utf8_fonts.h"   // the real size -> font table

// ---- framebuffer ----------------------------------------------------------
static uint8_t fb[SIM_W * SIM_H];

static void px(int x, int y) {
  if (x < 0 || x >= SIM_W || y < 0 || y >= SIM_H) return;
  fb[y * SIM_W + x] = 0;
}

struct SimGfx : Adafruit_GFX {
  void drawPixel(int16_t x, int16_t y, uint16_t c) override { if (c) px(x, y); }
};
static SimGfx simGfx;
static U8G2_FOR_ADAFRUIT_GFX simFont;

void Paint_SetPixel(uint16_t x, uint16_t y, uint16_t color) {
  if (color == BLACK) px(x, y);
}

int EPD_GetUTF8TextWidth(const char* s, uint16_t size) {
  EPD_SelectUTF8Font(&simFont, size);
  return simFont.getUTF8Width(s);
}

void EPD_ShowStringUTF8(uint16_t x, uint16_t y, const char* s, uint16_t size, uint16_t color) {
  EPD_SelectUTF8Font(&simFont, size);
  simFont.setForegroundColor(color == BLACK ? 1 : 0);
  simFont.drawUTF8(x, y + size, s);
}

void EPD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t) {
  int dx = abs((int)x1 - (int)x0), dy = abs((int)y1 - (int)y0);
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy;
  int x = x0, y = y0;
  for (;;) {
    px(x, y);
    if (x == (int)x1 && y == (int)y1) break;
    int e2 = 2 * err;
    if (e2 > -dy) { err -= dy; x += sx; }
    if (e2 <  dx) { err += dx; y += sy; }
  }
}

// Mirrors the device: a filled rectangle excludes its bottom row.
void EPD_DrawRectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t c, uint8_t mode) {
  if (mode) {
    for (int y = y0; y < (int)y1; y++) EPD_DrawLine(x0, y, x1, y, c);
  } else {
    EPD_DrawLine(x0, y0, x1, y0, c); EPD_DrawLine(x0, y0, x0, y1, c);
    EPD_DrawLine(x1, y1, x1, y0, c); EPD_DrawLine(x1, y1, x0, y1, c);
  }
}

// Mirrors the device's midpoint circle (filled mode only is used).
void EPD_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t, uint8_t) {
  int esp = 3 - (r << 1), xc = 0, yc = r;
  while (xc <= yc) {
    for (int s = xc; s <= yc; s++) {
      px(cx + xc, cy + s); px(cx - xc, cy + s); px(cx - s, cy + xc); px(cx - s, cy - xc);
      px(cx - xc, cy - s); px(cx + xc, cy - s); px(cx + s, cy - xc); px(cx + s, cy + xc);
    }
    if (esp < 0) esp += 4 * xc + 6;
    else { esp += 10 + 4 * (xc - yc); yc--; }
    xc++;
  }
}

// Mirrors EPD_ShowPicture(): draws at (x+1, y+1); a 0 bit is ink.
void EPD_ShowPicture(uint16_t x, uint16_t y, uint16_t sx, uint16_t sy,
                     const uint8_t bmp[], uint16_t) {
  x += 1; y += 1;
  int bytesPerRow = sx / 8;
  for (int r = 0; r < (int)sy; r++)
    for (int b = 0; b < bytesPerRow; b++) {
      uint8_t v = bmp[r * bytesPerRow + b];
      for (int t = 0; t < 8; t++)
        if (!((v << t) & 0x80)) px(x + b * 8 + t, y + r);
    }
}

static void simBegin() {
  memset(fb, 0xFF, sizeof(fb));
  simFont.begin(simGfx);
  simFont.setFontMode(1);
}

static void simWrite(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P5\n%d %d\n255\n", SIM_W, SIM_H);
  fwrite(fb, 1, sizeof(fb), f);
  fclose(f);
  printf("wrote %s\n", path);
}

#endif  // SIM_EPD_H
