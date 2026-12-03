#ifndef SIM_DATA_STUB_H
#define SIM_DATA_STUB_H
// Sample data for the host-side preview (sim/sim42.cpp). Mirrors the shape of
// the real globals in main_screen.h. Not compiled into the firmware.

#define WX_HOURS 12
#define WX_DAYS  3

struct WxNow  { int temp, feels, wind, humidity, code; bool isDay; };
struct WxHour { int hour, temp, pop, code; };
struct WxDay  { int tmin, tmax, pop, code, wday; };
struct WeatherData {
  WxNow now; WxHour hours[WX_HOURS]; int hourCount;
  WxDay days[WX_DAYS]; int dayCount;
  String sunrise, sunset;
  int todayYear, todayDay, todayMonth, todayWday;
  bool valid;
};

struct CalendarEvent { String summary, startTime; bool allDay; int startMin, endMin; };

// Sim: pretend "now" is SIM_NOW_MIN minutes past midnight (-1 = clock unset).
#ifndef SIM_NOW_MIN
#define SIM_NOW_MIN (13 * 60)
#endif
static bool calendarEventIsPast(const CalendarEvent& ev) {
  if (ev.allDay) return false;
  if (SIM_NOW_MIN < 0) return false;
  int endMin = ev.endMin;
  if (endMin < 0) { if (ev.startMin < 0) return false; endMin = ev.startMin + 60; }
  return endMin <= SIM_NOW_MIN;
}
struct CalendarDay   { String label; CalendarEvent events[5]; int eventCount; };

static WeatherData wx = {
  /* now      */ { 26, 27, 7, 47, 3, true },
  /* hours    */ {{21,25,18,3},{22,23,30,61},{23,22,20,61},{0,22,10,3},
                  {1,21,3,3},{2,20,5,2},{3,19,0,2},{4,19,0,0},
                  {5,18,0,0},{6,18,8,1},{7,19,28,3},{8,20,45,61}},
  /* hourCount*/ 12,
  /* days     */ {{18,31,30,3,6},{18,23,100,63,0},{17,27,3,1,1}},
  /* dayCount */ 3,
  "06:28", "20:40",
  2026, 17, 8, 0,
  true
};

static CalendarDay calendarDays[2] = {
  { "Today",    {{"Termin ganzer Tag","",true,-1,-1},
                 {"Sp\u00fclung Abwasserleitung","08:00",false,480,720},
                 {"Elterncaf\u00e9 Plus!","18:30",false,1110,1200}}, 3 },
  { "Tomorrow", {{"Turnen Kinder","10:00",false,600,660}}, 1 }
};
static int calendarTotalEvents = 4;

static String getStalenessMessage() { return String(""); }

// ---- solar (shapes mirror main_screen.h) ----------------------------------
const int STALE_THRESHOLD = 2;
struct SolarData {
  bool valid; int pvW, loadW, gridW, batteryW, batterySoc; bool stale; time_t updatedAt;
};
static SolarData solar = {true, 2600, 2400, 0, 200, 63, false, 0};
static int solarFailCount = 0;

#define SOLAR_HIST_MAX 192
#define SOLAR_HIST_NONE INT16_MIN
struct SolarHistory {
  bool valid; char date[11]; int startMin, stepMin, count;
  int16_t pv[SOLAR_HIST_MAX], load[SOLAR_HIST_MAX]; long pvWh, loadWh;
};
static SolarHistory solarHist = {};

struct SimConfig { String solarApiUrl; };
static SimConfig config = {"http://home-apis:3000/solar"};

// A cloudy-then-sunny day up to SIM_NOW_MIN: morning kettle spike, clouds
// around noon, an evening cooking peak.
static void simFillHistory() {
  SolarHistory& h = solarHist;
  h.valid = true;
  snprintf(h.date, sizeof(h.date), "%04d-%02d-%02d", wx.todayYear, wx.todayMonth, wx.todayDay);
  h.startMin = 6 * 60;
  h.stepMin = 5;
  int now = SIM_NOW_MIN < 0 ? 22 * 60 : SIM_NOW_MIN;
  h.count = (now - h.startMin) / h.stepMin;
  if (h.count > SOLAR_HIST_MAX) h.count = SOLAR_HIST_MAX;
  if (h.count < 0) h.count = 0;
  for (int i = 0; i < h.count; i++) {
    double t = (h.startMin + i * h.stepMin) / 60.0;
    double sun = t > 7.5 && t < 17 ? sin((t - 7.5) / 9.5 * M_PI) : 0;
    double cloud = (t > 10.5 && t < 12.5) ? 0.45 + 0.2 * sin(t * 9) : 1.0;
    int pv = (int)(sun * cloud * 3200);
    int load = 350 + (int)(120 * sin(t * 3));
    if (t > 7 && t < 7.6) load += 1800;          // breakfast
    if (t > 12 && t < 12.5) load += 1500;        // lunch
    if (t > 18 && t < 19) load += 2200;          // dinner
    h.pv[i] = (int16_t)((pv + 50) / 100 * 100);
    h.load[i] = (int16_t)((load + 50) / 100 * 100);
  }
  if (h.count > 40) { h.pv[40] = SOLAR_HIST_NONE; h.load[40] = SOLAR_HIST_NONE; }  // a gap
}

#endif
