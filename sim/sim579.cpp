// Host-side preview of the 5.79" solar block (src/solar_579.h).
//
// Only the solar block is the real device code. The temperatures and the
// pollen/UV row around it are redrawn here at the coordinates used in
// display_main_screen(), so the block's spacing can be judged in context.

#define SIM_W 396   // visible left half of the 5.79" panel
#define SIM_H 272
#include <cmath>
#include "sim_epd.h"

const int STALE_THRESHOLD = 2;
struct SolarData {
  bool valid; int pvW, loadW, gridW, batteryW, batterySoc; bool stale; time_t updatedAt;
};
static SolarData solar;
static int solarFailCount = 0;
struct SimConfig { String solarApiUrl; };
static SimConfig config = {"http://home-apis:3000/solar"};

#include "../src/solar_579.h"

static void centered(int cx, int y, const char* s, int size) {
  EPD_ShowStringUTF8(cx - EPD_GetUTF8TextWidth(s, size) / 2, y, s, size, BLACK);
}

// Mirrors the fixed parts of display_main_screen() (PANEL_579).
static void surroundings() {
  const int leftShift = 10, midX = SIM_W / 2 - leftShift;
  const int leftCenter = SIM_W / 4 - 10 - leftShift, rightCenter = SIM_W * 3 / 4 - leftShift;
  (void)midX;
  centered(leftCenter, 20, "4", 78);
  centered(leftCenter, 102, "Local", 16);
  centered(rightCenter, 20, "9", 78);
  centered(rightCenter, 102, "Aare", 16);
  const int bottomY = SIM_H - 60 + 5;
  centered(leftCenter + 5, bottomY, "none", 28);
  centered(leftCenter + 5, bottomY + 32, "pollen", 16);
  centered(rightCenter, bottomY, "1 low", 28);
  centered(rightCenter, bottomY + 32, "uv index", 16);
}

static void scenario(const char* out, SolarData s, int fails = 0, const char* override = "") {
  simBegin();
  solar = s;
  solarFailCount = fails;
  surroundings();
  drawSolarBlock(SIM_W / 2 - 10, String(override));
  simWrite(out);
}

int main() {
  scenario("sim579_day.pgm",     {true, 2600, 2400, 0, 200, 63, false, 0});
  scenario("sim579_export.pgm",  {true, 5400, 1200, -3800, 400, 97, false, 0});
  scenario("sim579_night.pgm",   {true, 0, 600, 0, -600, 41, false, 0});
  scenario("sim579_grid.pgm",    {true, 0, 1300, 1300, 0, 8, false, 0});
  scenario("sim579_stale.pgm",   {true, 1200, 800, 0, 0, 50, false, 0}, 0, "Weather data stale");
  scenario("sim579_nodata.pgm",  {false, 0, 0, 0, 0, 0, false, 0});
  return 0;
}
