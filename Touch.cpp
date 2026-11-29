#include "Touch.h"
#include "Config.h"
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

namespace {
SPIClass touchSPI(VSPI);
XPT2046_Touchscreen touch(TOUCH_CS_PIN, TOUCH_IRQ_PIN);
enum State { IDLE, PRESSING, HELD, RELEASING };
State state = IDLE;
uint32_t stateSince = 0;
uint32_t lastAccepted = 0;
int16_t touchX = -1, touchY = -1;
bool everAccepted = false;
}
namespace Touch {
void begin() {
  touchSPI.begin(TOUCH_CLK_PIN, TOUCH_MISO_PIN, TOUCH_MOSI_PIN, TOUCH_CS_PIN);
  touch.begin(touchSPI);
  touch.setRotation(1);
}
bool poll(uint32_t now) {
  const bool pressed = touch.touched();
  switch (state) {
    case IDLE:
      if (pressed) { state = PRESSING; stateSince = now; }
      break;
    case PRESSING:
      if (!pressed) state = IDLE;
      else if (now - stateSince >= TOUCH_PRESS_MS) {
        state = HELD;
        if (!everAccepted || now - lastAccepted >= TOUCH_COOLDOWN_MS) {
          lastAccepted = now;
          everAccepted = true;
          TS_Point point = touch.getPoint();
          int x = TOUCH_SWAP_AXES ? point.y : point.x;
          int y = TOUCH_SWAP_AXES ? point.x : point.y;
          x = constrain(map(x, TOUCH_RAW_X_MIN, TOUCH_RAW_X_MAX, 0, SCREEN_WIDTH-1), 0L, (long)SCREEN_WIDTH-1);
          y = constrain(map(y, TOUCH_RAW_Y_MIN, TOUCH_RAW_Y_MAX, 0, SCREEN_HEIGHT-1), 0L, (long)SCREEN_HEIGHT-1);
          if (TOUCH_INVERT_X) x = SCREEN_WIDTH-1-x;
          if (TOUCH_INVERT_Y) y = SCREEN_HEIGHT-1-y;
          touchX = x; touchY = y;
          Serial.printf("[TOUCH] raw=%d,%d pixel=%d,%d\n",point.x,point.y,touchX,touchY);
          return true;
        }
      }
      break;
    case HELD:
      if (!pressed) { state = RELEASING; stateSince = now; }
      break;
    case RELEASING:
      if (pressed) state = HELD;
      else if (now - stateSince >= TOUCH_RELEASE_MS) state = IDLE;
      break;
  }
  return false;
}
}

namespace Touch { int16_t lastX() { return touchX; } int16_t lastY() { return touchY; } }
