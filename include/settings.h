#pragma once
#include <Arduino.h>

#define SETTINGS_VERSION 3

struct Settings {
  uint16_t version;
  uint16_t toneHz;
  uint8_t  wpm;          // character speed
  uint8_t  farnsworth;   // effective speed (>= wpm means off)
  uint8_t  volume;       // 0..10
  uint8_t  keyMode;      // 0 iambic A, 1 iambic B, 2 straight key
  uint8_t  weight;       // dah length x10 (30 = 3.0 dits)
  uint8_t  swapPaddles;
  uint8_t  sidetone;
  uint8_t  showDecoded;
  uint8_t  adaptive;     // adaptive decoder timing
  uint8_t  lamp;         // on-screen key lamp
  uint8_t  kochLesson;   // 2..40
  uint8_t  groupSize;    // 1..10
  uint8_t  repeatPlay;   // loop player
  uint8_t  brightness;   // 1..10
  uint8_t  flip;         // rotate screen 180
  uint8_t  dimMin;       // dim after N minutes (0 = never)
  uint8_t  serialEcho;
  uint8_t  extKey;       // enable GPIO paddles
  char     callsign[14];
};
extern Settings S;

void   settingsDefaults();
void   settingsLoad();
void   settingsSave();
String memGet(int slot);                 // message memories M1..M4
void   memSet(int slot, const String&);
bool   touchCalLoad(uint16_t cal[8]);
void   touchCalSave(const uint16_t cal[8]);
void   touchCalClear();
