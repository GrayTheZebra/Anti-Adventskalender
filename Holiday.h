#pragma once
#include "ClockService.h"
#include <stdint.h>
namespace Holiday {
  enum Type : uint8_t { NONE, NEWYEAR, VALENTINE, APRIL_FOOLS, EASTER, HALLOWEEN, NEWYEAR_EVE };
  Type identify(const LocalDateTime& d);
  uint8_t messageIndex(Type type);
}
