#pragma once
#include <Arduino.h>
namespace Display {
  bool begin();
  void render();
  void bootStep(const char* step);
  void brightness(uint8_t value);
  void refreshBrightness();
}
