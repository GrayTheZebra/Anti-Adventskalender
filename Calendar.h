#pragma once
#include <Arduino.h>

namespace Calendar {
  void begin();
  // true, wenn Datum, Adventstatus oder Tuerenstatus sich aendert
  bool refresh();
  bool active();
  bool pending();
  bool locked();
  bool opened();
  bool openToday();
  uint8_t day();
  const char* doorLabel();
  const char* dailyMessage();
  bool clockValid();
  bool resetTestDoor();
  void resetAllDoors();
  uint32_t savedOpened(bool test);
  bool restoreOpened(uint32_t realKey, uint32_t testKey);
}
