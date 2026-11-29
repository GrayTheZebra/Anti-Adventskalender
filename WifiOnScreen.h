#pragma once
#include <Arduino.h>
class TFT_eSprite;

namespace WifiOnScreen {
  // Eigenstaendige WLAN-Einrichtung auf dem Touchdisplay.
  void begin();
  void update();
  bool visible();
  bool takeRedrawRequest();
  bool handleTouch(int16_t x, int16_t y);
  void render(TFT_eSprite& canvas);
  void open();
  void openNtpEditor();
  void openClockEditor();
  void close();
}
