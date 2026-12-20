#include "settings.h"
#include "config.h"
#include <Preferences.h>

Settings S;
static Preferences pf;

void settingsDefaults() {
  memset(&S, 0, sizeof(S));
  S.version = SETTINGS_VERSION;
  S.toneHz = 700;  S.wpm = 18;  S.farnsworth = 18;  S.volume = 7;
  S.keyMode = 1;   S.weight = 30;  S.sidetone = 1;  S.showDecoded = 1;
  S.adaptive = 1;  S.lamp = 1;  S.kochLesson = 2;  S.groupSize = 5;
  S.brightness = 8;  S.dimMin = 2;
  strlcpy(S.callsign, DEFAULT_CALLSIGN, sizeof(S.callsign));
}

void settingsLoad() {
  settingsDefaults();
  Settings t;
  pf.begin("z4dmorse", true);
  size_t n = pf.getBytes("cfg", &t, sizeof(t));
  pf.end();
  if (n == sizeof(t) && t.version == SETTINGS_VERSION) S = t;
}

void settingsSave() {
  pf.begin("z4dmorse", false);
  pf.putBytes("cfg", &S, sizeof(S));
  pf.end();
}

static const char* const MEM_DEFAULT[4] = {
  "CQ CQ CQ DE {CALL} {CALL} PSE K",
  "TNX FER QSO 73 DE {CALL} <SK>",
  "QRZ? DE {CALL}",
  "RST 599 599 QTH ? NAME ? BK",
};

String memGet(int slot) {
  slot &= 3;
  char key[4] = {'m', char('0' + slot), 0, 0};
  pf.begin("z4dmorse", true);
  String s = pf.getString(key, MEM_DEFAULT[slot]);
  pf.end();
  return s;
}

void memSet(int slot, const String& v) {
  slot &= 3;
  char key[4] = {'m', char('0' + slot), 0, 0};
  pf.begin("z4dmorse", false);
  pf.putString(key, v);
  pf.end();
}

bool touchCalLoad(uint16_t cal[8]) {
  pf.begin("z4dmorse", true);
  size_t n = pf.getBytes("tcal", cal, 16);
  pf.end();
  return n == 16;
}
void touchCalSave(const uint16_t cal[8]) {
  pf.begin("z4dmorse", false);
  pf.putBytes("tcal", cal, 16);
  pf.end();
}
void touchCalClear() {
  pf.begin("z4dmorse", false);
  pf.remove("tcal");
  pf.end();
}
