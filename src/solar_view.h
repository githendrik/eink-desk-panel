#ifndef SOLAR_VIEW_H
#define SOLAR_VIEW_H

// ---------------------------------------------------------------------------
// Solar drawing helpers shared by the 5.79" and 4.2" layouts.
//
// Icons are drawn from primitives rather than bitmaps: EPD_ShowPicture() is
// suspected in an unresolved boot crash (see tools/gen_weather_icons.py).
// They are designed on a 40 px grid and scaled to any box size.
//
// Needs `solar`, `solarFailCount` and STALE_THRESHOLD from main_screen.h.
// ---------------------------------------------------------------------------

#include "EPD_GUI.h"

const int SOLAR_ACTIVE_W = 50;               // below this a flow counts as off
const long SOLAR_MAX_AGE_SEC = 30L * 60;     // older snapshots show "as of"

enum SolarIcon { SOLAR_ICON_SUN, SOLAR_ICON_HOUSE, SOLAR_ICON_BATTERY, SOLAR_ICON_GRID };

// "1234" W -> "1.2" (kW, one decimal, sign dropped)
static String solarKw(int w) {
  int tenths = (abs(w) + 50) / 100;
  return String(tenths / 10) + "." + String(tenths % 10);
}

static void solarThickLine(int x0, int y0, int x1, int y1, int t) {
  for (int dx = 0; dx < t; dx++)
    for (int dy = 0; dy < t; dy++)
      EPD_DrawLine(x0 + dx, y0 + dy, x1 + dx, y1 + dy, BLACK);
}

static void solarFillRect(int x0, int y0, int x1, int y1) {
  EPD_DrawRectangle(x0, y0, x1, y1 + 1, BLACK, 1);
}

static void solarFrame(int x0, int y0, int x1, int y1, int t) {
  solarFillRect(x0, y0, x1, y0 + t - 1);
  solarFillRect(x0, y1 - t + 1, x1, y1);
  solarFillRect(x0, y0, x0 + t - 1, y1);
  solarFillRect(x1 - t + 1, y0, x1, y1);
}

// Draws a `size` px icon with its top-left at (x, y).
static void solarDrawIcon(SolarIcon icon, int x, int y, int soc, int size) {
  // Design-grid (40 px) coordinate -> pixels, and a stroke width that never vanishes.
  auto S = [size](int v) { return (v * size + 20) / 40; };
  auto T = [size](int t) { int s = (t * size + 20) / 40; return s < 1 ? 1 : s; };

  switch (icon) {
    case SOLAR_ICON_SUN: {
      int cx = x + S(19), cy = y + S(19);
      EPD_DrawCircle(cx, cy, S(9), BLACK, 1);
      const int dirs[8][2] = {{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1}};
      int t = T(3), o = t / 2;
      for (int i = 0; i < 8; i++) {
        bool diag = dirs[i][0] != 0 && dirs[i][1] != 0;
        int r0 = S(diag ? 10 : 13), r1 = S(diag ? 14 : 19);
        solarThickLine(cx + dirs[i][0] * r0 - o, cy + dirs[i][1] * r0 - o,
                       cx + dirs[i][0] * r1 - o, cy + dirs[i][1] * r1 - o, t);
      }
      break;
    }
    case SOLAR_ICON_HOUSE:
      solarThickLine(x + S(1), y + S(19), x + S(19), y + S(2), T(3));
      solarThickLine(x + S(19), y + S(2), x + S(37), y + S(19), T(3));
      solarFrame(x + S(6), y + S(18), x + S(33), y + S(39), T(3));
      solarFillRect(x + S(16), y + S(27), x + S(23), y + S(39));
      break;
    case SOLAR_ICON_BATTERY: {
      int t = T(3);
      int x0 = x, x1 = x + S(34), y0 = y + S(9), y1 = y + S(31);
      solarFrame(x0, y0, x1, y1, t);
      solarFillRect(x1 + 1, y + S(15), x + S(39), y + S(25));
      int gap = t + (size >= 30 ? 2 : 1);  // white ring between frame and level
      int inner = (x1 - gap) - (x0 + gap) + 1;
      int s = soc < 0 ? 0 : soc > 100 ? 100 : soc;
      int fill = inner * s / 100;
      if (fill > 0) solarFillRect(x0 + gap, y0 + gap, x0 + gap + fill - 1, y1 - gap);
      break;
    }
    case SOLAR_ICON_GRID:
      // Simple pylon: two converging legs, two cross-arms, one brace.
      solarThickLine(x + S(8), y + S(39), x + S(17), y + S(2), T(2));
      solarThickLine(x + S(30), y + S(39), x + S(21), y + S(2), T(2));
      solarFillRect(x + S(4), y + S(8), x + S(35), y + S(9));
      solarFillRect(x + S(8), y + S(17), x + S(31), y + S(18));
      solarThickLine(x + S(13), y + S(19), x + S(27), y + S(37), T(2));
      solarThickLine(x + S(26), y + S(19), x + S(12), y + S(37), T(2));
      break;
  }
}

// Filled arrow pointing right, `len` px long, centred vertically on `cy`.
static void solarBigArrow(int x, int cy, int len, int head) {
  solarFillRect(x, cy - 1, x + len - head, cy + 1);
  for (int i = 0; i < head; i++) {
    int h = head - 1 - i;
    EPD_DrawLine(x + len - head + i, cy - h, x + len - head + i, cy + h, BLACK);
  }
}

// 11x11 arrow in the box at (x, y). dir: 0=up 1=right 2=down 3=left
static void solarSmallArrow(int x, int y, int dir) {
  const int c = 5;
  for (int i = 0; i <= c; i++) {
    // head rows/cols: i = distance from the tip
    switch (dir) {
      case 0: EPD_DrawLine(x + c - i, y + i, x + c + i, y + i, BLACK); break;
      case 2: EPD_DrawLine(x + c - i, y + 10 - i, x + c + i, y + 10 - i, BLACK); break;
      case 1: EPD_DrawLine(x + 10 - i, y + c - i, x + 10 - i, y + c + i, BLACK); break;
      case 3: EPD_DrawLine(x + i, y + c - i, x + i, y + c + i, BLACK); break;
    }
  }
  if (dir == 0 || dir == 2) solarFillRect(x + c - 1, y + (dir == 0 ? 5 : 0), x + c + 1, y + (dir == 0 ? 10 : 5));
  else solarFillRect(x + (dir == 3 ? 5 : 0), y + c - 1, x + (dir == 3 ? 10 : 5), y + c + 1);
}

static bool solarIsOld() {
  if (solar.stale || solarFailCount >= STALE_THRESHOLD) return true;
  time_t now = time(NULL);
  if (now < 1000000000 || solar.updatedAt == 0) return false;
  return (long)(now - solar.updatedAt) > SOLAR_MAX_AGE_SEC;
}

// "HH:MM" local time of the snapshot, or "" if unknown.
static String solarAsOf() {
  if (solar.updatedAt == 0) return String("");
  struct tm tmv;
  localtime_r(&solar.updatedAt, &tmv);
  char buf[8];
  snprintf(buf, sizeof(buf), "%02d:%02d", tmv.tm_hour, tmv.tm_min);
  return String(buf);
}

#endif  // SOLAR_VIEW_H
