#pragma once
#include <Arduino.h>
namespace ui {
void begin();
void update();
void playText(const String& text);   // open the player with a text (used by serial CLI)
}
