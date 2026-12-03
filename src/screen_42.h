#ifndef SCREEN_42_H
#define SCREEN_42_H

// ---------------------------------------------------------------------------
// 4.2" panel layout (400 x 300) -- German calendar, solar and weather.
//
// This screen is deliberately different from the 5.79" one: it drops the Aare
// temperature, pollen, UV and weight widgets in favour of the family calendar,
// today's solar curve and a compact forecast.
//
//   y   0..120   calendar: full date header, then up to 4 rows of today's and
//                tomorrow's events
//   y 127        divider (8 px white either side)
//   y 135..203   solar: live flows on the left, today's production (light) and
//                consumption (dark line) curve on the right
//   y 211        divider (8 px white either side)
//   y 219..296   weather: big temperature, condition icon, tomorrow, and a
//                detail row (today's range, wind, rain)
// ---------------------------------------------------------------------------

#include "EPD_GUI.h"
#include "weather_icons.h"
#include "solar_view.h"

// --- German labels ---------------------------------------------------------

static const char* WD_LONG[7] = {
  "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag", "Sonntag"
};
static const char* WD_SHORT[7] = { "Mo", "Di", "Mi", "Do", "Fr", "Sa", "So" };
static const char* MONTH_DE[12] = {
  "Januar", "Februar", "M\u00e4rz", "April", "Mai", "Juni",
  "Juli", "August", "September", "Oktober", "November", "Dezember"
};

// Short German description for a WMO weather code.
static const char* wmoTextDe(int code) {
  switch (code) {
    case 0:  return "klar";
    case 1:  return "sonnig";
    case 2:  return "teils bew\u00f6lkt";
    case 3:  return "bedeckt";
    case 45: case 48: return "Nebel";
    case 51: case 53: case 55: return "Nieselregen";
    case 56: case 57: return "gefrierender Niesel";
    case 61: return "leichter Regen";
    case 63: return "Regen";
    case 65: return "starker Regen";
    case 66: case 67: return "gefrierender Regen";
    case 71: return "leichter Schnee";
    case 73: return "Schnee";
    case 75: return "starker Schnee";
    case 77: return "Schneegriesel";
    case 80: return "leichte Schauer";
    case 81: return "Schauer";
    case 82: return "starke Schauer";
    case 85: case 86: return "Schneeschauer";
    case 95: return "Gewitter";
    case 96: case 99: return "Gewitter mit Hagel";
    default: return "";
  }
}

// --- small drawing helpers -------------------------------------------------

static void s42_text(int x, int y, const char* s, int size) {
  EPD_ShowStringUTF8(x, y, s, size, BLACK);
}

static void s42_textRight(int xRight, int y, const char* s, int size) {
  EPD_ShowStringUTF8(xRight - EPD_GetUTF8TextWidth(s, size), y, s, size, BLACK);
}

static void s42_textCenter(int xCenter, int y, const char* s, int size) {
  EPD_ShowStringUTF8(xCenter - EPD_GetUTF8TextWidth(s, size) / 2, y, s, size, BLACK);
}

// Truncate in place until the string fits maxWidth, appending an ellipsis.
static void s42_fit(char* s, int maxWidth, int size) {
  if (EPD_GetUTF8TextWidth(s, size) <= maxWidth) return;
  while (strlen(s) > 1 && EPD_GetUTF8TextWidth(s, size) > maxWidth - 6) {
    s[strlen(s) - 1] = '\0';
  }
  strcat(s, ".");
}

// Horizontal precipitation-probability bar: outline plus proportional fill.
static void s42_popBar(int x, int y, int w, int h, int pop) {
  EPD_DrawRectangle(x, y, x + w, y + h, BLACK, 0);  // outline
  if (pop <= 0) return;
  int fill = (w - 2) * pop / 100;
  if (fill < 1) fill = 1;
  EPD_DrawRectangle(x + 1, y + 1, x + 1 + fill, y + h - 1, BLACK, 1);
}

static void s42_icon(int x, int y, int size, int code, bool isDay) {
  const uint8_t* bmp = (size == 24)
      ? weatherIcons24[weatherIconForCode(code, isDay)]
      : weatherIcons48[weatherIconForCode(code, isDay)];
  // EPD_ShowPicture draws at (x+1, y+1) and treats a 0 bit as ink.
  EPD_ShowPicture(x - 1, y - 1, size, size, bmp, BLACK);
}

// ---------------------------------------------------------------------------

// Render one calendar row. `label` is drawn in the left gutter (may be "").
static void s42_calRow(int y, const char* label, const CalendarEvent& ev,
                       int gutterX, int timeX, int sumX, int sumMaxW) {
  char buf[96];
  if (label && label[0]) s42_text(gutterX, y + 4, label, 12);
  s42_text(timeX, y, ev.allDay ? "ganzt." : ev.startTime.c_str(), 16);
  snprintf(buf, sizeof(buf), "%s", ev.summary.c_str());
  s42_fit(buf, sumMaxW, 16);
  s42_text(sumX, y, buf, 16);
}

// ===== Solar ===============================================================

// Live flows: [sun] 2.6 -> [house] 2.4, and below it -> [battery] 0.2 / 63%.
static void s42_solarFlows(int x, int top) {
  const int icon = 24, rowH = 28, valSize = 32;  // helvR18, caps ~18 px
  const int arrowW = 11, gap = 4;

  if (!solar.valid) {
    s42_text(x, top + 20, config.solarApiUrl.length() == 0 ? "Solar nicht" : "keine", 16);
    s42_text(x, top + 38, config.solarApiUrl.length() == 0 ? "eingerichtet" : "Solardaten", 16);
    return;
  }

  // Row centres; text is placed so its caps are centred on them.
  int c1 = top + icon / 2 + 1, c2 = c1 + rowH;
  auto textY = [&](int c) { return c + 9 - valSize; };

  String pv = solarKw(solar.pvW), load = solarKw(solar.loadW), batt = solarKw(solar.batteryW);

  int cx = x;
  solarDrawIcon(SOLAR_ICON_SUN, cx, c1 - icon / 2, 0, icon);
  cx += icon + gap;
  s42_text(cx, textY(c1), pv.c_str(), valSize);
  cx += EPD_GetUTF8TextWidth(pv.c_str(), valSize) + 6;

  // The second row hangs off the same arrow column.
  int arrowX = cx;
  solarSmallArrow(arrowX, c1 - 5, 1);
  cx = arrowX + arrowW + 6;
  solarDrawIcon(SOLAR_ICON_HOUSE, cx, c1 - icon / 2, 0, icon);
  s42_text(cx + icon + gap, textY(c1), load.c_str(), valSize);

  bool battActive = abs(solar.batteryW) >= SOLAR_ACTIVE_W;
  if (battActive) solarSmallArrow(arrowX, c2 - 5, solar.batteryW > 0 ? 1 : 3);  // charging: into it
  solarDrawIcon(SOLAR_ICON_BATTERY, cx, c2 - icon / 2, solar.batterySoc, icon);
  s42_text(cx + icon + gap, textY(c2), battActive ? batt.c_str() : "0.0", valSize);

  char buf[32];
  snprintf(buf, sizeof(buf), "%d%%", solar.batterySoc);
  s42_text(cx, c2 + icon / 2 - 2, buf, 12);

  if (solarIsOld()) {
    String t = solarAsOf();
    snprintf(buf, sizeof(buf), "Stand %s", t.length() > 0 ? t.c_str() : "?");
    s42_text(x, c2 + icon / 2 - 2, buf, 12);
  }
}

static bool s42_histIsToday() {
  if (!solarHist.valid || solarHist.count == 0 || !wx.valid) return false;
  char today[11];
  snprintf(today, sizeof(today), "%04d-%02d-%02d", wx.todayYear, wx.todayMonth, wx.todayDay);
  return strcmp(today, solarHist.date) == 0;
}

// Value (W) at minute `m` after midnight, linearly interpolated between bin
// centres. Returns false where there is no data.
static bool s42_histAt(const int16_t* v, int m, int& out) {
  const SolarHistory& h = solarHist;
  int rel = m - h.startMin;
  if (rel < 0 || rel >= h.count * h.stepMin) return false;
  // Position in bin-centre units: bin i's centre sits at (i + 0.5) * step.
  int pos2 = rel * 2 - h.stepMin;                 // 2x minutes from bin 0's centre
  int i = pos2 < 0 ? 0 : pos2 / (2 * h.stepMin);
  int j = i + 1 < h.count ? i + 1 : i;
  if (v[i] == SOLAR_HIST_NONE) return false;
  if (pos2 < 0 || j == i || v[j] == SOLAR_HIST_NONE) { out = v[i]; return true; }
  int frac = pos2 - i * 2 * h.stepMin;            // 0 .. 2*step
  out = v[i] + (v[j] - v[i]) * frac / (2 * h.stepMin);
  return true;
}

// Today's curve, 06:00-22:00. Production is a light dotted area with a solid
// edge, consumption a 2 px dark line.
static void s42_solarChart(int x0, int x1, int top, int base) {
  const int fromMin = 6 * 60, toMin = 22 * 60;
  const int w = x1 - x0, h = base - top;

  // Hour ticks and labels under the baseline.
  EPD_DrawLine(x0, base, x1, base, BLACK);
  for (int hr = 6; hr <= 22; hr++) {
    int x = x0 + (hr * 60 - fromMin) * w / (toMin - fromMin);
    bool major = hr % 3 == 0;
    EPD_DrawLine(x, base + 1, x, base + (major ? 3 : 1), BLACK);
    if (major) {
      char lbl[4];
      snprintf(lbl, sizeof(lbl), "%d", hr);
      s42_textCenter(x, base + 3, lbl, 8);
    }
  }

  if (!s42_histIsToday()) return;

  // Scale: day's peak rounded up to whole kW.
  int peak = 0;
  for (int i = 0; i < solarHist.count; i++) {
    if (solarHist.pv[i] != SOLAR_HIST_NONE && solarHist.pv[i] > peak) peak = solarHist.pv[i];
    if (solarHist.load[i] != SOLAR_HIST_NONE && solarHist.load[i] > peak) peak = solarHist.load[i];
  }
  int kw = (peak + 999) / 1000;
  if (kw < 1) kw = 1;
  const int maxW = kw * 1000;

  int prevPv = -1, prevLoad = -1;
  for (int col = 0; col <= w; col++) {
    int m = fromMin + col * (toMin - fromMin) / w;
    int x = x0 + col;
    int pv, load;

    if (s42_histAt(solarHist.pv, m, pv)) {
      int yPv = base - 1 - pv * (h - 1) / maxW;
      for (int y = yPv + 1; y < base; y++)
        if ((x + y) % 2 == 0 && y % 2 == 0) Paint_SetPixel(x, y, BLACK);
      int a = prevPv < 0 ? yPv : prevPv;
      EPD_DrawLine(x, a < yPv ? a : yPv, x, a < yPv ? yPv : a, BLACK);
      prevPv = yPv;
    } else {
      prevPv = -1;
    }

    if (s42_histAt(solarHist.load, m, load)) {
      int yL = base - 2 - load * (h - 2) / maxW;
      int a = prevLoad < 0 ? yL : prevLoad;
      int lo = a < yL ? a : yL, hi = a < yL ? yL : a;
      EPD_DrawRectangle(x, lo, x, hi + 2, BLACK, 1);   // 2 px tall, joined
      prevLoad = yL;
    } else {
      prevLoad = -1;
    }
  }

  char buf[12];
  snprintf(buf, sizeof(buf), "%d kW", kw);
  s42_text(x0 + 2, top - 2, buf, 8);
}

// ===== Layout ==============================================================

void draw_layout_42() {
  char buf[96];

  const int L = 10;    // left margin
  const int R = 390;   // right margin

  // ===== Calendar (top) =============================================
  // Day labels live in a left gutter so adding the "Morgen" section costs no
  // extra rows. At most 4 rows fit above the solar band; tomorrow keeps at
  // least one of them when it has events.
  {
    const int gutterX = L;        // "Heute" / "Morgen"
    const int timeX   = L + 62;   // "08:00" / "ganzt."
    const int sumX    = L + 120;  // event title
    const int sumMaxW = R - sumX;
    const int pitch   = 20;
    const int maxRows = 4;
    int y = 40;

    // Header: full date, e.g. "Montag, 17. August 2026"
    if (wx.valid) {
      snprintf(buf, sizeof(buf), "%s, %d. %s %d",
               WD_LONG[wx.todayWday % 7], wx.todayDay,
               MONTH_DE[(wx.todayMonth - 1) % 12], wx.todayYear);
      s42_text(L, 2, buf, 32);
    }
    if (getStalenessMessage().length() > 0) {
      s42_textRight(R, 14, "veraltet", 12);
    }

    // Today, skipping events that have already finished
    int upcoming[5], nToday = 0, hidden = 0;
    for (int i = 0; i < calendarDays[0].eventCount && i < 5; i++) {
      if (calendarEventIsPast(calendarDays[0].events[i])) hidden++;
      else upcoming[nToday++] = i;
    }
    int nTomorrow = calendarDays[1].eventCount;
    int todayRows = nToday > 0 ? nToday : 1;
    int cap = maxRows - (nTomorrow > 0 ? 1 : 0);
    if (todayRows > cap) todayRows = cap;
    int tomorrowRows = nTomorrow < maxRows - todayRows ? nTomorrow : maxRows - todayRows;

    if (nToday == 0) {
      s42_text(gutterX, y + 4, "Heute", 12);
      s42_text(timeX, y, hidden > 0 ? "keine Termine mehr" : "keine Termine", 16);
      y += pitch;
    }
    for (int r = 0; r < todayRows && r < nToday; r++) {
      s42_calRow(y, r == 0 ? "Heute" : "", calendarDays[0].events[upcoming[r]],
                 gutterX, timeX, sumX, sumMaxW);
      y += pitch;
    }
    for (int i = 0; i < tomorrowRows; i++) {
      s42_calRow(y, i == 0 ? "Morgen" : "", calendarDays[1].events[i],
                 gutterX, timeX, sumX, sumMaxW);
      y += pitch;
    }
  }

  // Every band keeps SEP_PAD px of white on both sides of a divider.
  const int SEP_PAD = 8;
  const int sep1 = 127, sep2 = 211;
  const int bandTop = sep1 + SEP_PAD, bandBottom = sep2 - SEP_PAD;

  EPD_DrawLine(L, sep1, R, sep1, BLACK);

  // ===== Solar (middle) =============================================
  s42_solarFlows(L, bandTop);
  EPD_DrawLine(172, bandTop, 172, bandBottom, BLACK);
  s42_solarChart(182, R, bandTop + 6, bandBottom - 12);  // hour labels below the base

  EPD_DrawLine(L, sep2, R, sep2, BLACK);

  // ===== Weather (bottom) ===========================================
  if (wx.valid) {
    // Big current temperature in logisoso50 (size 62): baseline at y + 62,
    // digits 50 px tall.
    const int tempBase = sep2 + SEP_PAD + 50;
    snprintf(buf, sizeof(buf), "%d", wx.now.temp);
    int tw = EPD_GetUTF8TextWidth(buf, 62);
    s42_text(L + 4, tempBase - 62, buf, 62);
    s42_text(L + 4 + tw + 3, tempBase - 50 - 2, "o", 16);

    // Condition icon, centred on the digits.
    int iconX = L + 4 + tw + 22;
    s42_icon(iconX, tempBase - 25 - 24, 48, wx.now.code, wx.now.isDay);

    // Tomorrow, right-aligned to the margin (the icon may push the left
    // edge no further than just past the current-weather icon).
    const int mx = iconX + 64;
    if (wx.dayCount > 1) {
      const WxDay& d = wx.days[1];
      snprintf(buf, sizeof(buf), "Morgen: %d\u00b0/%d\u00b0", d.tmin, d.tmax);
      s42_textRight(R, 220, buf, 16);
      snprintf(buf, sizeof(buf), "%s", wmoTextDe(d.code));
      s42_fit(buf, R - (mx + 30), 16);
      int lineX = R - 30 - EPD_GetUTF8TextWidth(buf, 16);
      s42_icon(lineX, 242, 24, d.code, true);
      s42_text(lineX + 30, 246, buf, 16);
    }

    // Detail row: today's range, wind, rain.
    const int dy = 278;
    snprintf(buf, sizeof(buf), "Heute %d\u00b0/%d\u00b0", wx.days[0].tmin, wx.days[0].tmax);
    s42_text(L + 4, dy, buf, 16);
    snprintf(buf, sizeof(buf), "Wind %d km/h", wx.now.wind);
    s42_textCenter((L + R) / 2 + 12, dy, buf, 16);
    snprintf(buf, sizeof(buf), "Regen %d%%", wx.days[0].pop);
    s42_textRight(R, dy, buf, 16);
  }
}

#endif  // SCREEN_42_H
