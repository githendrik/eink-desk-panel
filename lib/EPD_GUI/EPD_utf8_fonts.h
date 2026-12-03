#ifndef EPD_UTF8_FONTS_H
#define EPD_UTF8_FONTS_H

// Size -> u8g2 font for EPD_ShowStringUTF8 / EPD_GetUTF8TextWidth. Text is
// drawn with its baseline at y + size. The exact sizes (EPD_FONT_*, see
// EPD_GUI.h) pick fonts that the ranges would skip.
//
// Header-only so the host simulator (sim/) selects exactly the same fonts.

#include <U8g2_for_Adafruit_GFX.h>
#include "EPD_GUI.h"

static inline void EPD_SelectUTF8Font(U8G2_FOR_ADAFRUIT_GFX* f, uint16_t size1)
{
  if (size1 == EPD_FONT_HELV12) {
    f->setFont(u8g2_font_helvR12_tf);      // 12pt Helvetica with Latin-1
  } else if (size1 == EPD_FONT_LOGISOSO38) {
    f->setFont(u8g2_font_logisoso38_tf);   // 38px Logisoso
  } else if (size1 <= 8) {
    f->setFont(u8g2_font_6x10_tf);         // 6x10 pixel font with Latin-1
  } else if (size1 <= 12) {
    f->setFont(u8g2_font_7x13_tf);         // 7x13 pixel font with Latin-1
  } else if (size1 <= 16) {
    f->setFont(u8g2_font_9x15_tf);         // 9x15 pixel font with Latin-1
  } else if (size1 <= 24) {
    f->setFont(u8g2_font_helvR14_tf);      // 14pt Helvetica with Latin-1
  } else if (size1 <= 48) {
    f->setFont(u8g2_font_helvR18_tf);      // 18pt Helvetica with Latin-1
  } else if (size1 <= 62) {
    f->setFont(u8g2_font_logisoso50_tf);   // 50px Logisoso
  } else if (size1 <= 78) {
    f->setFont(u8g2_font_logisoso62_tn);   // 62px Logisoso (numbers only)
  } else if (size1 <= 92) {
    f->setFont(u8g2_font_logisoso78_tn);   // 78px Logisoso (numbers only)
  } else {
    f->setFont(u8g2_font_logisoso92_tn);   // 92px Logisoso (numbers only)
  }
}

#endif  // EPD_UTF8_FONTS_H
