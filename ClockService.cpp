#include "ClockService.h"
#include "Config.h"
#include "NetworkService.h"
#include <time.h>
#include <sys/time.h>
#include <Preferences.h>

namespace {
bool testing = false;
bool manual = false;
time_t manualEpoch = 0;
uint32_t manualSince = 0;
String ntpHost = "pool.ntp.org";

void startNtp() {
  // Zeitzone wird durch TZ separat gesetzt.
  configTime(0, 0, ntpHost.c_str(), "time.cloudflare.com");
}

time_t virtualEpoch = 0;
uint32_t virtualSince = 0;

bool validDate(int year, int month, int day) {
  if (year < 2020 || year > 2099 || month < 1 || month > 12 || day < 1) return false;
  static const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  int maxDay = days[month - 1];
  if (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))) ++maxDay;
  return day <= maxDay;
}

bool validTime(int hour, int minute, int second) {
  return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59 && second >= 0 && second <= 59;
}

bool toEpoch(int y, int mo, int d, int h, int mi, int s, time_t &epoch) {
  if (!validDate(y,mo,d) || !validTime(h,mi,s)) return false;
  struct tm local = {};
  local.tm_year = y - 1900;
  local.tm_mon = mo - 1;
  local.tm_mday = d;
  local.tm_hour = h;
  local.tm_min = mi;
  local.tm_sec = s;
  local.tm_isdst = -1;
  epoch = mktime(&local);
  if (epoch == (time_t)-1) return false;
  // Zur Sicherheit unmoegliche lokale Zeiten am DST-Uebergang ablehnen.
  struct tm check = {};
  localtime_r(&epoch, &check);
  return check.tm_year == local.tm_year && check.tm_mon == local.tm_mon &&
         check.tm_mday == local.tm_mday && check.tm_hour == h &&
         check.tm_min == mi && check.tm_sec == s;
}

time_t activeEpoch() {
  if (testing) return virtualEpoch + ((uint32_t)(millis()-virtualSince)/1000UL);
  if (manual) return manualEpoch + ((uint32_t)(millis()-manualSince)/1000UL);
  return time(nullptr);
}

LocalDateTime fromEpoch(time_t epoch) {
  LocalDateTime result;
  if (epoch < 1577836800) return result;
  struct tm out = {};
  if (!localtime_r(&epoch, &out)) return result;
  result.valid = true;
  result.year = out.tm_year + 1900;
  result.month = out.tm_mon + 1;
  result.day = out.tm_mday;
  result.hour = out.tm_hour;
  result.minute = out.tm_min;
  result.second = out.tm_sec;
  return result;
}

bool applyEpoch(time_t epoch) {
  if (testing) {
    virtualEpoch = epoch;
    virtualSince = millis();
    return true;
  }
  struct timeval tv = {};
  tv.tv_sec = epoch;
  return settimeofday(&tv, nullptr) == 0;
}
}

namespace ClockService {
String ntpServer() { return ntpHost; }
bool setNtpServer(const String& input) {
  String candidate = input;
  candidate.trim();
  // NTP verlangt einen Hostnamen oder eine IPv4-Adresse, keine URL.
  if (candidate.isEmpty() || candidate.length() > 63) return false;
  for (size_t i = 0; i < candidate.length(); ++i) {
    char c = candidate[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '.' || c == '-')) return false;
  }
  if (candidate[0] == '.' || candidate[0] == '-' ||
      candidate[candidate.length()-1] == '.' || candidate[candidate.length()-1] == '-') return false;
  Preferences prefs;
  if (!prefs.begin("clock", false)) return false;
  bool saved = prefs.putString("ntp", candidate) == candidate.length();
  prefs.end();
  if (!saved) return false;
  ntpHost = candidate;
  startNtp();
  Serial.printf("[UHR] NTP-Server gespeichert: %s\n", ntpHost.c_str());
  return true;
}
void begin() {
  setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
  tzset();
  // NTP synchronisiert, sobald das per WiFiManager konfigurierte WLAN online ist.
  Preferences prefs;
  if (prefs.begin("clock", true)) {
    ntpHost = prefs.getString("ntp", "pool.ntp.org");
    prefs.end();
  }
  if (ntpHost.isEmpty()) ntpHost = "pool.ntp.org";
  startNtp();
  Serial.printf("[UHR] NTP: %s; Europe/Berlin\n", ntpHost.c_str());
}

void update(uint32_t now) {
  (void)now;
  // WLAN-Verwaltung laeuft ueber NetworkService::update().

}

LocalDateTime localNow() { return fromEpoch(activeEpoch()); }
bool testMode() { return testing; }
bool manualMode() { return manual && !testing; }
bool setManualDateTime(int y,int mo,int d,int h,int mi,int s) {
  time_t epoch=0;
  if (!toEpoch(y,mo,d,h,mi,s,epoch)) return false;
  manualEpoch=epoch; manualSince=millis(); manual=true; testing=false;
  Serial.println("[UHR] Manuelle Uhr aktiviert (ohne NTP, laeuft bis Stromausfall)");
  return true;
}

void setTestMode(bool enabled) {
  if (enabled == testing) return;
  if (enabled) {
    time_t initial = time(nullptr);
    // Ohne echte Adventszeit einen sofort nutzbaren Testtag bereitstellen.
    LocalDateTime dt = fromEpoch(initial);
    if (!dt.valid || dt.month != 12 || dt.day > 25) {
      toEpoch(2026, 12, 1, 8, 0, 0, initial);
    }
    virtualEpoch = initial;
    virtualSince = millis();
  }
  testing = enabled;
}

bool setDateTime(int y, int mo, int d, int h, int mi, int s) {
  time_t epoch = 0;
  return toEpoch(y,mo,d,h,mi,s,epoch) && applyEpoch(epoch);
}

bool setDate(int y, int mo, int d) {
  LocalDateTime current = localNow();
  return setDateTime(y,mo,d,current.valid ? current.hour : 8,
                     current.valid ? current.minute : 0,
                     current.valid ? current.second : 0);
}

bool setTime(int h, int mi, int s) {
  LocalDateTime current = localNow();
  if (!current.valid) return false;
  return setDateTime(current.year,current.month,current.day,h,mi,s);
}
}
