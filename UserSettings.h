#pragma once
#include <Arduino.h>
namespace UserSettings {
 void begin();
 uint8_t awake();
 uint8_t relax();
 uint8_t sleep();
 bool nightEnabled();
 uint8_t nightStart();
 uint8_t nightEnd();
 uint8_t nightBrightness();
 bool set(uint8_t awake, uint8_t relax, uint8_t sleep, bool night, uint8_t start, uint8_t end, uint8_t nightLevel);
 void reset();
}
