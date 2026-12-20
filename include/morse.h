#pragma once
#include <Arduino.h>
#include <vector>

namespace morse {

struct Entry { const char* label; const char* pat; };
extern const Entry TABLE[];
extern const size_t TABLE_N;

const char* patternFor(char c);                 // 'A' -> ".-"
const char* patternForLabel(const char* label); // "AR" or "<AR>" -> ".-.-."
const char* decode(const char* pat);            // ".-" -> "A" (or "<AR>")

struct Timing { uint32_t unit, dit, dah, gap, letter, word; };
Timing timing();                                // from Settings (WPM, weight, Farnsworth)

extern const char KOCH_ORDER[];
String kochSet(int lesson);                     // first lesson+? characters of the Koch order
String randomGroup(const String& set, int n);
String randomCallsign();
String randomWord();
String expand(const String& s);                 // {CALL} -> callsign

// ---- iambic / straight keyer (non-blocking) --------------------------------
class Keyer {
 public:
  void reset();
  bool update(uint32_t now, bool dit, bool dah, bool key);   // returns tone state
 private:
  enum { IDLE, ON, GAP } st = IDLE;
  bool curDah = false, ditL = false, dahL = false;
  uint32_t until = 0;
  void start(bool d, uint32_t now);
};

// ---- timing based decoder ----------------------------------------------------
class Decoder {
 public:
  String text;                    // decoded history
  char   cur[12] = {0};           // pattern being keyed
  uint8_t n = 0;
  bool   adaptive = true;
  float  unit = 80;               // ms per dit
  void (*onChar)(const char* label) = nullptr;
  void reset(float u);
  void key(bool down, uint32_t now);
  void tick(uint32_t now);
 private:
  bool isDown = false, spaceDone = true;
  uint32_t tDown = 0, tUp = 0;
  void checkGap(uint32_t now);
  void flush();
};

// ---- text -> Morse player (non-blocking) ------------------------------------
class Player {
 public:
  void start(const String& text, int fromChar = 0, bool loop = false);
  void stop();
  void pause(bool p, uint32_t now);
  bool update(uint32_t now);      // returns tone state
  bool running() const { return run; }
  bool paused() const { return pz; }
  int  sentIndex() const { return idx; }   // chars [0..idx] already sent
 private:
  struct Seg { uint16_t ms; int16_t idx; bool on; };
  std::vector<Seg> segs;
  size_t pos = 0;
  uint32_t segEnd = 0, pauseAt = 0;
  bool run = false, pz = false, lp = false, started = false;
  int idx = -1;
};

}  // namespace morse
