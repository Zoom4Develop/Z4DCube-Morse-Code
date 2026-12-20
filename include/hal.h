#pragma once
#include <Arduino.h>
#include "config.h"
#if USE_M5
  #include <M5Unified.h>
#else
  #include <LovyanGFX.hpp>
#endif

#define C565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

namespace hal {

enum Key : uint8_t { K_NONE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_CHAR, K_TOUCH };
struct Event { Key key; char ch; int16_t x, y; };
struct TouchPt { int16_t x, y; };

void begin();                       // init display, input, audio
void update();                      // call every loop
void applySettings();               // brightness / rotation
void createCanvas();
lgfx::LGFX_Device& display();
lgfx::LGFX_Sprite& canvas();
void present();                     // push canvas to screen

bool pollEvent(Event& e);
int  touchPoints(TouchPt* p, int max);
void keyerActive(bool on);          // true: buttons act as paddles (no nav events)
bool ditDown();
bool dahDown();
bool keyDown();
void calibrateTouch();              // touch boards without factory calibration
uint32_t lastInputMs();
void wake();

void toneOn(uint16_t hz, uint8_t vol);
void toneOff();
void playSplashSound(const uint8_t* wav, size_t len);   // async, one shot
void splashSoundFinish();                                // release audio resources used by splash
int  battery();                                          // 0..100 or -1
bool charging();
void dim(bool on);

}  // namespace hal
