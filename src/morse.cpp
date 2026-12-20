#include "morse.h"
#include "settings.h"

namespace morse {

// Prosigns first so decoding prefers <AR>, <BT>, <KN>, <AS> over + = ( &
const Entry TABLE[] = {
  {"<AR>", ".-.-."}, {"<BT>", "-...-"}, {"<KN>", "-.--."}, {"<AS>", ".-..."},
  {"<SK>", "...-.-"}, {"<CT>", "-.-.-"}, {"<SN>", "...-."}, {"<HH>", "........"},
  {"<SOS>", "...---..."},
  {"A", ".-"},   {"B", "-..."}, {"C", "-.-."}, {"D", "-.."},  {"E", "."},   {"F", "..-."},
  {"G", "--."},  {"H", "...."}, {"I", ".."},   {"J", ".---"}, {"K", "-.-"}, {"L", ".-.."},
  {"M", "--"},   {"N", "-."},   {"O", "---"},  {"P", ".--."}, {"Q", "--.-"},{"R", ".-."},
  {"S", "..."},  {"T", "-"},    {"U", "..-"},  {"V", "...-"}, {"W", ".--"}, {"X", "-..-"},
  {"Y", "-.--"}, {"Z", "--.."},
  {"0", "-----"},{"1", ".----"},{"2", "..---"},{"3", "...--"},{"4", "....-"},
  {"5", "....."},{"6", "-...."},{"7", "--..."},{"8", "---.."},{"9", "----."},
  {".", ".-.-.-"},{",", "--..--"},{"?", "..--.."},{"'", ".----."},{"!", "-.-.--"},
  {"/", "-..-."}, {"(", "-.--."}, {")", "-.--.-"},{"&", ".-..."},{":", "---..."},
  {";", "-.-.-."},{"=", "-...-"}, {"+", ".-.-."}, {"-", "-....-"},{"_", "..--.-"},
  {"\"", ".-..-."},{"$", "...-..-"},{"@", ".--.-."},
};
const size_t TABLE_N = sizeof(TABLE) / sizeof(TABLE[0]);

const char* patternFor(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  for (size_t i = 0; i < TABLE_N; i++)
    if (TABLE[i].label[0] == c && TABLE[i].label[1] == 0) return TABLE[i].pat;
  return nullptr;
}

const char* patternForLabel(const char* label) {
  String l(label);
  l.toUpperCase();
  if (l.length() && l[0] != '<') l = "<" + l + ">";
  for (size_t i = 0; i < TABLE_N; i++)
    if (l == TABLE[i].label) return TABLE[i].pat;
  return nullptr;
}

const char* decode(const char* pat) {
  for (size_t i = 0; i < TABLE_N; i++)
    if (!strcmp(TABLE[i].pat, pat)) return TABLE[i].label;
  return nullptr;
}

Timing timing() {
  Timing t;
  float u = 1200.0f / (S.wpm < 5 ? 5 : S.wpm);
  t.unit = (uint32_t)(u + 0.5f);
  t.dit = t.unit;
  t.dah = (uint32_t)(u * S.weight / 10.0f);
  t.gap = t.unit;
  float letter = 3 * u, word = 7 * u;
  if (S.farnsworth < S.wpm && S.farnsworth >= 5) {       // Farnsworth spacing
    float c = S.wpm, s = S.farnsworth;
    float fu = (60.0f * c - 37.2f * s) / (19.0f * c * s) * 1000.0f;
    letter = 3 * fu;  word = 7 * fu;
  }
  t.letter = (uint32_t)letter;
  t.word = (uint32_t)word;
  return t;
}

// LCWO / Koch order
const char KOCH_ORDER[] = "KMRSUAPTLOWI.NJEF0Y,VG5/Q9ZH38B?427C1D6X";

String kochSet(int lesson) {
  int n = strlen(KOCH_ORDER);
  if (lesson < 2) lesson = 2;
  if (lesson > n) lesson = n;
  return String(KOCH_ORDER).substring(0, lesson);
}

String randomGroup(const String& set, int n) {
  String s;
  for (int i = 0; i < n; i++) s += set[random(set.length())];
  return s;
}

String randomCallsign() {
  static const char* L = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  String s;
  if (random(3) == 0) s += L[random(26)];
  s += L[random(26)];
  s += char('0' + random(10));
  int suf = 1 + random(3);
  for (int i = 0; i < suf; i++) s += L[random(26)];
  return s;
}

String randomWord() {
  static const char* W[] = {"THE","AND","QTH","RIG","ANT","WX","NAME","RST","FB","OM","YL","PSE",
    "AGN","BK","CQ","DX","ES","HR","HW","UR","TNX","GM","GA","GE","73","88","CUL","SRI",
    "WID","ABT","BAND","LOOP","DIPOLE","MORSE","KEY","PADDLE","RADIO","SIGNAL","POWER","MAST"};
  return W[random(sizeof(W) / sizeof(W[0]))];
}

String expand(const String& s) {
  String r = s;
  r.replace("{CALL}", S.callsign);
  return r;
}

// ============================ Keyer =========================================
void Keyer::reset() { st = IDLE; curDah = ditL = dahL = false; until = 0; }

void Keyer::start(bool d, uint32_t now) {
  Timing t = timing();
  curDah = d;
  st = ON;
  ditL = dahL = false;
  until = now + (d ? t.dah : t.dit);
}

bool Keyer::update(uint32_t now, bool dit, bool dah, bool key) {
  if (S.keyMode == 2) return key || dit || dah;     // straight key: any contact keys the tone
  if (S.swapPaddles) { bool t = dit; dit = dah; dah = t; }
  Timing t = timing();
  switch (st) {
    case IDLE:
      if (dit || dah) { start(dah && !dit, now); return true; }
      return key;
    case ON:
      if (dit) ditL = true;
      if (dah) dahL = true;
      if ((int32_t)(now - until) >= 0) { st = GAP; until = now + t.gap; return false; }
      return true;
    case GAP:
      if (dit) ditL = true;
      if (dah) dahL = true;
      if ((int32_t)(now - until) >= 0) {
        bool wd = dit, wh = dah;
        if (S.keyMode == 1) { wd = wd || ditL; wh = wh || dahL; }   // mode B: squeeze memory
        if (wd && wh)  start(!curDah, now);                          // alternate while squeezed
        else if (wd)   start(false, now);
        else if (wh)   start(true, now);
        else { st = IDLE; return false; }
        return true;
      }
      return false;
  }
  return false;
}

// ============================ Decoder =======================================
void Decoder::reset(float u) {
  text = ""; cur[0] = 0; n = 0; unit = u;
  isDown = false; spaceDone = true; tDown = tUp = 0;
}

void Decoder::flush() {
  if (!n) return;
  const char* l = decode(cur);
  const char* out = l ? l : "?";
  text += out;
  if (text.length() > 240) text.remove(0, text.length() - 200);
  if (S.serialEcho) Serial.print(out);
  if (onChar) onChar(out);
  cur[0] = 0; n = 0;
}

void Decoder::checkGap(uint32_t now) {
  if (isDown || tUp == 0) return;
  float g = (float)(now - tUp);
  if (n && g >= 2.2f * unit) flush();
  if (!n && !spaceDone && g >= 5.0f * unit && text.length() && !text.endsWith(" ")) {
    text += ' ';
    spaceDone = true;
    if (S.serialEcho) Serial.print(' ');
    if (onChar) onChar(" ");
  }
}

void Decoder::key(bool down, uint32_t now) {
  if (down) {
    if (!isDown) { checkGap(now); isDown = true; tDown = now; }
  } else if (isDown) {
    isDown = false; tUp = now;
    float d = (float)(now - tDown);
    bool dah = d >= 2.0f * unit;
    if (adaptive) {
      if (!dah) unit = 0.8f * unit + 0.2f * d;
      else if (d < 6.0f * unit) unit = 0.8f * unit + 0.2f * (d / 3.0f);
      if (unit < 24) unit = 24;
      if (unit > 250) unit = 250;
    }
    if (n < sizeof(cur) - 1) { cur[n++] = dah ? '-' : '.'; cur[n] = 0; }
    spaceDone = false;
  }
}

void Decoder::tick(uint32_t now) { checkGap(now); }

// ============================ Player ========================================
void Player::stop() { run = false; pz = false; segs.clear(); pos = 0; idx = -1; }

void Player::start(const String& text, int fromChar, bool loop) {
  Timing t = timing();
  segs.clear();
  auto addOff = [&](uint32_t ms, int i) {
    if (!segs.empty() && !segs.back().on) segs.back().ms = max<uint32_t>(segs.back().ms, ms);
    else segs.push_back({(uint16_t)min<uint32_t>(ms, 65000), (int16_t)i, false});
  };
  int len = text.length();
  for (int i = max(0, fromChar); i < len;) {
    char c = text[i];
    const char* pat = nullptr;
    int endI = i;
    if (c == '<') {
      int e = text.indexOf('>', i);
      if (e > i) { pat = patternForLabel(text.substring(i, e + 1).c_str()); endI = e; }
    } else if (c == ' ') {
      if (!segs.empty()) addOff(t.word, i);
      i++;
      continue;
    } else {
      pat = patternFor(c);
    }
    if (pat) {
      for (const char* p = pat; *p; p++) {
        segs.push_back({(uint16_t)(*p == '-' ? t.dah : t.dit), (int16_t)(p[1] ? i - 1 : endI), true});
        if (p[1]) addOff(t.gap, i); else addOff(t.letter, endI);
      }
    }
    i = endI + 1;
  }
  if (!segs.empty() && !segs.back().on) {
    if (loop) segs.back().ms = 1500;          // pause before the beacon repeats
    else segs.pop_back();
  }
  pos = 0; run = !segs.empty(); pz = false; lp = loop; started = false;
  idx = fromChar - 1;
}

void Player::pause(bool p, uint32_t now) {
  if (!run || p == pz) return;
  if (p) pauseAt = now; else segEnd += now - pauseAt;
  pz = p;
}

bool Player::update(uint32_t now) {
  if (!run || pz) return false;
  if (!started) { started = true; segEnd = now + segs[0].ms; }
  while ((int32_t)(now - segEnd) >= 0) {
    if (segs[pos].on) idx = segs[pos].idx;
    pos++;
    if (pos >= segs.size()) {
      if (lp) { pos = 0; idx = -1; segEnd += segs[0].ms; continue; }
      run = false;
      return false;
    }
    segEnd += segs[pos].ms;
  }
  return segs[pos].on;
}

}  // namespace morse
