#pragma once
#include <Arduino.h>
namespace Touch {
  void begin();
  bool poll(uint32_t now);
  int16_t lastX();
  int16_t lastY();
}
