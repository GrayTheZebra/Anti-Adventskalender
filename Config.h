#pragma once
#include <Arduino.h>

// Release-Version zentral fuer Sketch und serielle Diagnose.
#define ANTI_ADVENT_VERSION "1.0.0"

// =============================================
// Anti-Adventskalender – benutzerseitige Optionen
// =============================================
// WLAN wird zur Laufzeit ueber WiFiManager eingerichtet.
// Keine Zugangsdaten oder WLAN-Passwoerter im Sketch.
// Touch-Kalibrierung fuer die Display-Ecke (Rohwerte nach setRotation(1)).
// Bei abweichender CYD-Revision im seriellen Monitor pruefen.
static constexpr int TOUCH_RAW_X_MIN = 200;
static constexpr int TOUCH_RAW_X_MAX = 3900;
static constexpr int TOUCH_RAW_Y_MIN = 200;
static constexpr int TOUCH_RAW_Y_MAX = 3900;
static constexpr bool TOUCH_SWAP_AXES = false;
static constexpr bool TOUCH_INVERT_X = false;
static constexpr bool TOUCH_INVERT_Y = false;

// Testmodus wird zur Laufzeit ueber den seriellen Monitor gesteuert.

// Hardware: ESP32-2432S028 (Dual USB), ST7789, XPT2046
static constexpr uint8_t BACKLIGHT_PIN = 21;
static constexpr uint8_t TOUCH_CS_PIN = 33;
static constexpr uint8_t TOUCH_IRQ_PIN = 36;
static constexpr uint8_t TOUCH_CLK_PIN = 25;
static constexpr uint8_t TOUCH_MISO_PIN = 39;
static constexpr uint8_t TOUCH_MOSI_PIN = 32;
static constexpr int16_t SCREEN_WIDTH = 320;
static constexpr int16_t SCREEN_HEIGHT = 240;

// Ablauf
static constexpr uint32_t MESSAGE_INTERVAL_MS = 30000;
// Nach einer spontanen Bemerkung wieder den Tagesspruch anzeigen.
static constexpr uint32_t DAILY_MESSAGE_RETURN_MS = 12000;
static constexpr uint32_t RELAX_AFTER_MS = 120000;
static constexpr uint32_t SLEEP_AFTER_MS = 300000;
static constexpr uint32_t CLICK_TIMEOUT_MS = 10000;
static constexpr uint32_t BLINK_DURATION_MS = 140;
static constexpr uint32_t TOUCH_PRESS_MS = 40;
static constexpr uint32_t TOUCH_RELEASE_MS = 150;
static constexpr uint32_t TOUCH_COOLDOWN_MS = 250;
static constexpr uint32_t NOTICE_DURATION_MS = 4500;
static constexpr uint8_t BRIGHTNESS_AWAKE = 255;
static constexpr uint8_t BRIGHTNESS_RELAX = 180;
static constexpr uint8_t BRIGHTNESS_SLEEP = 75;

// Animationen der Adventstuer
static constexpr uint32_t HATCH_DURATION_MS = 3800;
static constexpr uint32_t HATCH_SLIDE_MS = 350;
static constexpr uint32_t HATCH_FRAME_MS = 35;
static constexpr uint32_t DOOR_OPEN_DURATION_MS = 750;
static constexpr uint32_t DOOR_FRAME_MS = 50;
