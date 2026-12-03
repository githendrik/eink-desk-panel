// Host stub of the two Adafruit classes U8g2_for_Adafruit_GFX builds on, so
// the simulator can render text with the real u8g2 fonts.
#ifndef SIM_ADAFRUIT_GFX_H
#define SIM_ADAFRUIT_GFX_H

#include <cstdint>
#include <cstddef>

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t* buf, size_t n) {
    size_t c = 0;
    while (n--) c += write(*buf++);
    return c;
  }
};

class Adafruit_GFX {
 public:
  virtual ~Adafruit_GFX() {}
  virtual void drawPixel(int16_t x, int16_t y, uint16_t color) = 0;
  virtual void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
    for (int16_t i = 0; i < w; i++) drawPixel(x + i, y, color);
  }
  virtual void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
    for (int16_t i = 0; i < h; i++) drawPixel(x, y + i, color);
  }
};

#endif
