// Host-side preview for the 4.2" layout.
//
// Compiles the REAL src/screen_42.h, so the layout code being previewed is the
// same code that runs on the device. Text is rendered with the real u8g2 fonts
// (see sim_epd.h), so widths and glyphs are pixel-exact.

#define SIM_W 400
#define SIM_H 300
#include <cmath>
#include "sim_epd.h"

// ---- data the layout reads ------------------------------------------------
#include "data_stub.h"

// The real layout, compiled verbatim.
#include "../src/screen_42.h"

int main(int argc, char** argv) {
  simBegin();
  simFillHistory();
  draw_layout_42();
  simWrite(argc > 1 ? argv[1] : "sim42.pgm");
  return 0;
}
