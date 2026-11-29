#pragma once
#include <Arduino.h>
namespace Character {
  void begin();
  void update(uint32_t now);
  void touch(uint32_t now);
  void calendarChanged();
}
