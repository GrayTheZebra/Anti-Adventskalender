#pragma once
#include <Arduino.h>
namespace Messages {
  const char* randomNormal();
  const char* randomClickComment(uint8_t clicks);
  const char* randomWake();
  const char* randomTooEarly();
  void tooEarlyForTime(int hour, int minute, char* output, size_t capacity);
  const char* adventMessage(uint8_t day);
  bool hasAdventOverride(uint8_t day);
  uint16_t flexibleDailyCount();
  const char* flexibleDailyMessage(uint16_t index);
  uint8_t randomClickGoal();
  // Webverwaltung: feste Kategorien und persistente Ueberschreibungen
  void begin();
  uint8_t repetitionLimit();
  bool setRepetitionLimit(uint8_t count);
  uint8_t categoryCount();
  const char* categoryName(uint8_t category);
  uint8_t entryCount(uint8_t category);
  const char* entry(uint8_t category, uint8_t index);
  bool setEntry(uint8_t category, uint8_t index, const String& text);
  bool resetEntry(uint8_t category, uint8_t index);
  bool isOverridden(uint8_t category, uint8_t index);
  void resetAll();
  void migrateLegacyDaily();
  const char* randomAmbient();
  const char* holidayMessage(uint8_t index);
}
