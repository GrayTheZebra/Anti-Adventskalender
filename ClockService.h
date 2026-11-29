#pragma once
#include <Arduino.h>

struct LocalDateTime {
  bool valid = false;
  int year = 0;
  int month = 0;
  int day = 0;
  int hour = 0;
  int minute = 0;
  int second = 0;
};

namespace ClockService {
  void begin();
  String ntpServer();
  bool setNtpServer(const String& name);
  void update(uint32_t now);
  LocalDateTime localNow();
  bool testMode();
  bool manualMode();
  bool setManualDateTime(int year,int month,int day,int hour,int minute,int second);
  void setTestMode(bool enabled);
  bool setDate(int year, int month, int day);
  bool setTime(int hour, int minute, int second);
  bool setDateTime(int year, int month, int day, int hour, int minute, int second);
}
