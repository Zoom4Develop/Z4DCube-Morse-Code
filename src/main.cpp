// ============================================================================
//  Z4DCube MorseCode  -  Morse code trainer / keyer / decoder / player
//  Targets: M5Stack Cardputer ADV, StickS3, Tab5, ESP32 LCD touch boards
// ============================================================================
#include <Arduino.h>
#include "config.h"
#include "hal.h"
#include "morse.h"
#include "settings.h"
#include "splash.h"
#include "ui.h"

// ---- tiny serial console (USB) : configure any target without a keyboard ----
static String line;
static void cliHelp() {
  Serial.println(F("Z4DCube MorseCode CLI:\n"
    "  STATUS | CALL <sign> | WPM <5-45> | FARN <5-45> | TONE <Hz> | VOL <0-10>\n"
    "  MODE A|B|S | SWAP 0|1 | LESSON <2-40> | M1..M4 <text> | SEND <text> | SAVE | RESET"));
}
static void cliLine(String l) {
  l.trim();
  if (!l.length()) return;
  int sp = l.indexOf(' ');
  String cmd = (sp < 0 ? l : l.substring(0, sp)); cmd.toUpperCase();
  String arg = (sp < 0 ? "" : l.substring(sp + 1)); arg.trim();
  int v = arg.toInt();
  bool ok = true;
  if (cmd == "HELP") cliHelp();
  else if (cmd == "STATUS") {
    Serial.printf("%s v%s [%s]\n call=%s wpm=%d farn=%d tone=%d vol=%d mode=%d weight=%d lesson=%d\n",
                  APP_NAME, APP_VERSION, TARGET_LABEL, S.callsign, S.wpm, S.farnsworth, S.toneHz, S.volume, S.keyMode, S.weight, S.kochLesson);
  }
  else if (cmd == "CALL") { arg.toUpperCase(); strlcpy(S.callsign, arg.c_str(), sizeof(S.callsign)); }
  else if (cmd == "WPM")  S.wpm = constrain(v, 5, 45);
  else if (cmd == "FARN") S.farnsworth = constrain(v, 5, 45);
  else if (cmd == "TONE") S.toneHz = constrain(v, 300, 1500);
  else if (cmd == "VOL")  S.volume = constrain(v, 0, 10);
  else if (cmd == "LESSON") S.kochLesson = constrain(v, 2, 40);
  else if (cmd == "SWAP") S.swapPaddles = v ? 1 : 0;
  else if (cmd == "MODE") { arg.toUpperCase(); S.keyMode = arg == "A" ? 0 : arg == "B" ? 1 : 2; }
  else if (cmd.length() == 2 && cmd[0] == 'M' && cmd[1] >= '1' && cmd[1] <= '4') memSet(cmd[1] - '1', arg);
  else if (cmd == "SEND") ui::playText(arg);
  else if (cmd == "SAVE") { settingsSave(); }
  else if (cmd == "RESET") { settingsDefaults(); settingsSave(); }
  else ok = false;
  if (S.farnsworth > S.wpm) S.farnsworth = S.wpm;
  if (cmd != "HELP" && cmd != "STATUS") { hal::applySettings(); settingsSave(); }
  Serial.println(ok ? "OK" : "?  (type HELP)");
}
static void cliPoll() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { cliLine(line); line = ""; }
    else if (line.length() < 120) line += c;
  }
}

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());
  settingsLoad();            // before hal::begin so rotation / brightness are right
  hal::begin();
  hal::createCanvas();
  splash::play();            // GIF x2 + sound x1
  ui::begin();
  Serial.printf("%s v%s ready (%s)\n", APP_NAME, APP_VERSION, TARGET_LABEL);
}

void loop() {
  hal::update();
  ui::update();
  cliPoll();
}
