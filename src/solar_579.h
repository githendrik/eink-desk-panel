#ifndef SOLAR_579_H
#define SOLAR_579_H

// ---------------------------------------------------------------------------
// Solar block for the 5.79" middle band, in place of the Aare text.
// Sized to sit centred in the gap between the temperature labels (bottom
// ~y=117) and the pollen/UV values (top ~y=226).
//
// Needs solar_view.h, `config` and the EPD primitives. Also compiled by the
// host simulator (sim/sim579.cpp).
// ---------------------------------------------------------------------------

#include "solar_view.h"

const int SOLAR_ICON = 36;                     // headline icon box, px
const int SOLAR_HEAD_SIZE = EPD_FONT_LOGISOSO46;
const int SOLAR_HEAD_H = 46;                   // logisoso46 digit height
const int SOLAR_DETAIL_SIZE = EPD_FONT_HELV12;
const int SOLAR_DETAIL_CAP = 12;               // helvR12 cap height

// A detail line made of text runs and inline arrows (the fonts have no arrow glyphs).
struct SolarSeg { const char* text; int arrow; };  // arrow < 0: text run
const int SOLAR_SMALL_ARROW_W = 11 + 4;            // arrow plus spacing

static int solarSegsWidth(const SolarSeg* segs, int n) {
  int w = 0;
  for (int i = 0; i < n; i++)
    w += segs[i].arrow >= 0 ? SOLAR_SMALL_ARROW_W : EPD_GetUTF8TextWidth(segs[i].text, SOLAR_DETAIL_SIZE);
  return w;
}

static void solarDrawSegs(const SolarSeg* segs, int n, int centerX, int y) {
  int x = centerX - solarSegsWidth(segs, n) / 2;
  for (int i = 0; i < n; i++) {
    if (segs[i].arrow >= 0) {
      // Centre the 11 px arrow on the caps, which sit above the baseline at y+size.
      solarSmallArrow(x + 2, y + SOLAR_DETAIL_SIZE - SOLAR_DETAIL_CAP / 2 - 5, segs[i].arrow);
      x += SOLAR_SMALL_ARROW_W;
    } else {
      EPD_ShowStringUTF8(x, y, segs[i].text, SOLAR_DETAIL_SIZE, BLACK);
      x += EPD_GetUTF8TextWidth(segs[i].text, SOLAR_DETAIL_SIZE);
    }
  }
}

// Draws the solar headline and detail line, centred between the temperature
// labels and the stats row: headline glyphs ~137..183, detail caps ~194..206.
// `override` (non-empty) replaces the detail line, e.g. the staleness warning.
static void drawSolarBlock(int centerX, const String& override) {
  const int headBase = 183;
  const int headY = headBase - SOLAR_HEAD_SIZE;
  const int headMidY = headBase - SOLAR_HEAD_H / 2;
  const int detailY = headBase + 11 + SOLAR_DETAIL_CAP - SOLAR_DETAIL_SIZE;

  if (!solar.valid) {
    const char* msg = config.solarApiUrl.length() == 0 ? "solar not configured" : "no solar data";
    int w = EPD_GetUTF8TextWidth(msg, 28);
    EPD_ShowStringUTF8(centerX - w / 2, headMidY - 19, msg, 28, BLACK);
    if (override.length() > 0) {
      SolarSeg seg = {override.c_str(), -1};
      solarDrawSegs(&seg, 1, centerX, detailY);
    }
    return;
  }

  // Headline: <source> -> <house>. At night the source becomes whatever
  // actually feeds the house.
  bool night = solar.pvW < SOLAR_ACTIVE_W;
  bool fromBattery = night && solar.batteryW <= -SOLAR_ACTIVE_W;
  bool fromGrid = night && !fromBattery && solar.gridW >= SOLAR_ACTIVE_W;

  SolarIcon srcIcon = fromBattery ? SOLAR_ICON_BATTERY : fromGrid ? SOLAR_ICON_GRID : SOLAR_ICON_SUN;
  String srcText = fromBattery ? String(solar.batterySoc) + "%" : fromGrid ? String("") : solarKw(solar.pvW);
  String loadText = solarKw(solar.loadW);

  const int iconGap = 5, arrowGap = 11, arrowLen = 27;
  int srcW = srcText.length() > 0 ? iconGap + EPD_GetUTF8TextWidth(srcText.c_str(), SOLAR_HEAD_SIZE) : 0;
  int loadW = iconGap + EPD_GetUTF8TextWidth(loadText.c_str(), SOLAR_HEAD_SIZE);
  int total = SOLAR_ICON + srcW + arrowGap + arrowLen + arrowGap + SOLAR_ICON + loadW;
  int x = centerX - total / 2;
  int iconY = headMidY - SOLAR_ICON / 2;

  solarDrawIcon(srcIcon, x, iconY, solar.batterySoc, SOLAR_ICON);
  x += SOLAR_ICON;
  if (srcText.length() > 0) {
    EPD_ShowStringUTF8(x + iconGap, headY, srcText.c_str(), SOLAR_HEAD_SIZE, BLACK);
    x += srcW;
  }
  x += arrowGap;
  solarBigArrow(x, headMidY, arrowLen, 10);
  x += arrowLen + arrowGap;
  solarDrawIcon(SOLAR_ICON_HOUSE, x, iconY, 0, SOLAR_ICON);
  x += SOLAR_ICON;
  EPD_ShowStringUTF8(x + iconGap, headY, loadText.c_str(), SOLAR_HEAD_SIZE, BLACK);

  // Detail line: warning > data age > active flows
  if (override.length() > 0) {
    SolarSeg seg = {override.c_str(), -1};
    solarDrawSegs(&seg, 1, centerX, detailY);
    return;
  }

  if (solarIsOld()) {
    String t = solarAsOf();
    String asOf = t.length() > 0 ? "as of " + t : String("solar stale");
    SolarSeg seg = {asOf.c_str(), -1};
    solarDrawSegs(&seg, 1, centerX, detailY);
    return;
  }

  SolarSeg segs[8];
  int n = 0;
  String gridKw = solarKw(solar.gridW);
  String battKw = solarKw(solar.batteryW);
  bool battActive = abs(solar.batteryW) >= SOLAR_ACTIVE_W;
  String battLabel = fromBattery ? String("batt ") : "batt " + String(solar.batterySoc) + "%" + (battActive ? " " : "");

  if (abs(solar.gridW) >= SOLAR_ACTIVE_W) {
    segs[n++] = {"grid ", -1};
    segs[n++] = {nullptr, solar.gridW > 0 ? 3 : 1};  // import: <-, export: ->
    segs[n++] = {gridKw.c_str(), -1};
    segs[n++] = {"  \xC2\xB7  ", -1};
  }
  segs[n++] = {battLabel.c_str(), -1};
  if (battActive) {
    segs[n++] = {nullptr, solar.batteryW > 0 ? 0 : 2};  // charging: up
    segs[n++] = {battKw.c_str(), -1};
  }
  solarDrawSegs(segs, n, centerX, detailY);
}

#endif  // SOLAR_579_H
