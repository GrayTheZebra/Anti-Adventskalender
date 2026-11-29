#pragma once
#include <Arduino.h>
#include <FS.h>
namespace DailyPool {
  static constexpr uint16_t MAX_ITEMS = 700;
  bool begin();
  bool ready();
  uint16_t count();
  const char* text(uint16_t index);
  const char* category(uint16_t index);
  bool set(uint16_t index, const String& category, const String& text);
  bool add(const String& category, const String& text);
  bool erase(uint16_t index);
  bool resetDefaults();
  bool importCsv(File& csv, String& error);
  void exportCsv(Print& out);
  bool save();
}
