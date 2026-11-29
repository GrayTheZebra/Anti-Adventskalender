#pragma once
#include <Arduino.h>

enum CharacterMood : uint8_t { AWAKE, RELAXED, SLEEPING };
enum DoorEffect : uint8_t { DOOR_NONE, DOOR_HATCH, DOOR_OPENING };

struct AppState {
  CharacterMood mood = AWAKE;
  bool settingsOpen = false;
  bool wifiResetConfirm = false;
  DoorEffect doorEffect = DOOR_NONE;
  uint32_t doorEffectSince = 0;
  const char* hatchMessage = nullptr;
  char hatchMessageBuffer[192] = {};
  uint8_t expression = 0;
  bool blinking = false;
  uint32_t blinkStarted = 0;
  uint32_t lastBlink = 0;
  uint32_t blinkInterval = 5000;
  uint32_t lastMessage = 0;
  // Bei gueltiger Uhrzeit: voruebergehende Klickantwort statt Tagesspruch.
  uint32_t dailyOverrideSince = 0;
  bool dailyOverrideActive = false;
  uint32_t lastInteraction = 0;
  const char* displayedText = nullptr;
  const char* ambientText = nullptr;
  uint32_t ambientSince = 0;
  uint32_t lastAmbient = 0;
  const char* noticeText = nullptr;
  uint32_t noticeStarted = 0;
  uint8_t clickCount = 0;
  uint8_t clickGoal = 1;
  uint32_t lastClick = 0;
};

extern AppState app;
