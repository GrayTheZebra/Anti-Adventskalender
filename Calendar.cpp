#include "Calendar.h"
#include "ClockService.h"
#include "Messages.h"
#include "Config.h"
#include <Preferences.h>

namespace {
Preferences prefs;
bool calendarActive = false;
bool dayOpened = false;
bool timeValid = false;
uint8_t currentDay = 0;
int currentHour = 0;
uint32_t currentDateKey = 0;
bool currentTestMode = false;
int assignmentYear = -1;
uint16_t assignmentCount = 0;
uint16_t dayToPool[26] = {};
uint16_t currentDailyIndex = 0;

uint16_t gcd16(uint16_t a, uint16_t b) {
  while (b) {uint16_t t=a%b; a=b; b=t;} return a;
}
// Gleicher Tag im gleichen Jahr => gleicher Eintrag; ohne NVS-Schreibzugriff.
// Die Schrittweite ist zum Poolumfang teilerfremd, damit benachbarte
// Tage erst nach einem kompletten Durchlauf denselben Spruch erhalten.
uint16_t indexForDay(int year, uint16_t ordinal) {
  const uint16_t n=Messages::flexibleDailyCount();
  if(!n) return 0;
  uint16_t stride=13;
  while(gcd16(stride,n)!=1) ++stride;
  const uint32_t offset=((uint32_t)year*2654435761UL+0xA17DA7E5UL)%n;
  return (offset+(uint32_t)(ordinal-1)*stride)%n;
}
void assignYear(int year) {
  const uint16_t n=Messages::flexibleDailyCount();
  if(year==assignmentYear && assignmentCount==n) return;
  assignmentYear=year;
  assignmentCount=n;
  for(uint8_t day=1;day<=25;day++) {
    // Dezember beginnt mit Tag 335 (im Schaltjahr 336).
    bool leap=year%4==0 && (year%100!=0 || year%400==0);
    dayToPool[day]=indexForDay(year,(leap?335:334)+day);
  }
  Serial.printf("[KALENDER] %u freie Sprueche im Jahr %d\n",(unsigned)n,year);
}

// Tagesnummer im Jahr, einschliesslich Schaltjahren.
uint16_t dayOfYear(int year, int month, int day) {
  static const uint16_t start[] = {0,0,31,59,90,120,151,181,212,243,273,304,334};
  if (month < 1 || month > 12) return 0;
  const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  return start[month] + day + (leap && month > 2 ? 1 : 0);
}

char doorBuffer[72] = "";

void rebuildLabel() {
  if (!calendarActive) { doorBuffer[0] = '\0'; return; }
  if (currentHour < 7) {
    snprintf(doorBuffer, sizeof(doorBuffer),
             "TUERCHEN %02u - ERST AB 07:00", currentDay);
  } else {
    snprintf(doorBuffer, sizeof(doorBuffer),
             "TUERCHEN %02u - JETZT OEFFNEN", currentDay);
  }
}
}

namespace Calendar {
void begin() {
  prefs.begin("antiadvent", false);
  refresh();
}

bool refresh() {
  const LocalDateTime clock = ClockService::localNow();
  const bool valid = clock.valid;
  const bool newActive = clock.valid && clock.month == 12 && clock.day >= 1 && clock.day <= 25;
  const uint8_t newDay = newActive ? clock.day : 0;
  const int newHour = clock.hour;
  if (clock.valid) {
    assignYear(clock.year);
    const uint16_t count = Messages::flexibleDailyCount();
    const uint16_t ordinal = dayOfYear(clock.year, clock.month, clock.day);
    currentDailyIndex = (count > 0 && ordinal > 0) ? indexForDay(clock.year, ordinal) : 0;
  }
  // Jahr/Monat/Tag bestimmen den persistenten Schluessel
  const uint32_t newKey = clock.valid ?
    (uint32_t)clock.year * 10000UL + clock.month * 100UL + clock.day : 0;
  const char* storageKey = ClockService::testMode() ? "testOpened" : "openedDay";

  bool changed = (timeValid != valid || calendarActive != newActive ||
                  currentDateKey != newKey || currentDay != newDay ||
                  currentTestMode != ClockService::testMode());
  if (newKey != currentDateKey || currentTestMode != ClockService::testMode()) {
    dayOpened = newActive && (prefs.getUInt(storageKey, 0) == newKey);
  }
  const bool oldLocked = calendarActive && !dayOpened && currentHour < 7;
  const bool newLocked = newActive && !dayOpened && newHour < 7;
  if (oldLocked != newLocked) changed = true;

  timeValid = valid;
  calendarActive = newActive;
  currentDay = newDay;
  currentHour = newHour;
  currentDateKey = newKey;
  currentTestMode = ClockService::testMode();
  rebuildLabel();
  return changed;
}

bool active() { return calendarActive; }
bool pending() { return calendarActive && !dayOpened; }
bool locked() { return pending() && currentHour < 7; }
bool opened() { return calendarActive && dayOpened; }
bool clockValid() { return timeValid; }
void resetAllDoors() {
  prefs.remove("testOpened");
  prefs.remove("openedDay");
  dayOpened=false;
  rebuildLabel();
}
uint32_t savedOpened(bool test) {return prefs.getUInt(test ? "testOpened" : "openedDay",0);}
bool restoreOpened(uint32_t realKey,uint32_t testKey) {
  bool a=prefs.putUInt("openedDay",realKey)==sizeof(uint32_t);
  bool b=prefs.putUInt("testOpened",testKey)==sizeof(uint32_t);
  currentDateKey=0;
  refresh();
  return a&&b;
}
bool resetTestDoor() {
  if (!ClockService::testMode()) return false;
  prefs.remove("testOpened");
  dayOpened = false;
  rebuildLabel();
  return true;
}
uint8_t day() { return currentDay; }
const char* doorLabel() { return doorBuffer; }
const char* dailyMessage() {
  if (!timeValid) return "Warte auf die Uhrzeit.";
  // Ausserhalb der Adventstage wird jeden Tag ein anderes Tagesmotto
  // aus dem freien Sprueche-Pool angezeigt (stabil bei Neustarts).
  if (!calendarActive) return Messages::flexibleDailyMessage(currentDailyIndex);
  // Im WebUI bewusst gesetzte Datumstexte haben Vorrang.
  // Nikolaus, Heiligabend und 25.12. bleiben fest reserviert.
  if (currentDay == 6 || currentDay == 24 || currentDay == 25 ||
      Messages::hasAdventOverride(currentDay)) {
    return Messages::adventMessage(currentDay);
  }
  return Messages::flexibleDailyMessage(dayToPool[currentDay]);
}

bool openToday() {
  if (!calendarActive || dayOpened || currentHour < 7) return false;
  // Erst NVS speichern, dann als geoeffnet markieren
  if (prefs.putUInt(currentTestMode ? "testOpened" : "openedDay", currentDateKey) != sizeof(uint32_t)) {
    Serial.println("[KALENDER] Warnung: NVS-Speichern fehlgeschlagen");
    return false;
  }
  dayOpened = true;
  Serial.printf("[KALENDER] Tuerchen %u geoeffnet\n", currentDay);
  return true;
}
} // namespace Calendar
