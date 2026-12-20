// Z4DCube MorseCode - user interface (all targets share this code)
#include "ui.h"
#include "hal.h"
#include "morse.h"
#include "settings.h"
#include "qr_donate.h"
#include <vector>

using hal::Event;
using namespace hal;

namespace ui {

// ============================================================ theme / helpers
static const uint16_t C_BG    = C565(8, 14, 28);
static const uint16_t C_PANEL = C565(18, 32, 62);
static const uint16_t C_SEL   = C565(24, 70, 150);
static const uint16_t C_ACC   = C565(0, 200, 255);
static const uint16_t C_TXT   = C565(225, 236, 250);
static const uint16_t C_DIM   = C565(120, 140, 172);
static const uint16_t C_OK    = C565(60, 220, 140);
static const uint16_t C_BAD   = C565(255, 80, 90);
static const uint16_t C_WARN  = C565(255, 200, 60);

static lgfx::LGFX_Sprite* cv;
static int W, H, barH, footH, rowH;
static float SC = 1;
static bool dirty = true;
static bool lamp = false;

static inline int px(float v) { return (int)(v * SC + 0.5f); }

static void setF(float size = 1.0f) {
  cv->setFont(&lgfx::fonts::Font2);
  cv->setTextSize(SC * size);
}
static int fh() { return cv->fontHeight(); }
static void txt(int x, int y, const String& s, uint16_t col, float size = 1.0f, int datum = 0) {
  setF(size);
  // my codes: 0 top-left, 1 top-center, 2 top-right, 4 middle-center
  cv->setTextDatum((lgfx::textdatum::textdatum_t)(datum == 4 ? 5 : datum));
  cv->setTextColor(col);
  cv->drawString(s, x, y);
}
static void box(int x, int y, int w, int h, uint16_t fill, uint16_t border = 0) {
  cv->fillRoundRect(x, y, w, h, px(3), fill);
  if (border) cv->drawRoundRect(x, y, w, h, px(3), border);
}
static bool hit(int x, int y, int rx, int ry, int rw, int rh) {
  return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

static void layout() {
  cv = &hal::canvas();
  W = cv->width(); H = cv->height();
  SC = min(max(1.0f, H / 135.0f), 3.4f);
  setF(1);
  barH = fh() + px(4);
  rowH = fh() + px(6);
  footH = HAS_TOUCH ? fh() + px(10) : fh() + px(3);
}

// ============================================================ screen stack
struct Screen {
  const char* title;
  void (*enter)();
  void (*ev)(const Event&);
  void (*tick)(uint32_t);
  void (*draw)();
  bool nav;                       // draw footer nav bar on touch devices
};
static const Screen* stk[8];
static int sp = 0;
static void push(const Screen* s) { if (sp < 8) { stk[sp++] = s; if (s->enter) s->enter(); dirty = true; } }
static void pop() { if (sp > 1) { sp--; dirty = true; } }

static void header(const char* title, const String& right = "") {
  cv->fillRect(0, 0, W, barH, C_PANEL);
  cv->drawFastHLine(0, barH, W, C_ACC);
  int tx = px(4);
#if HAS_TOUCH
  box(0, 0, barH + px(8), barH, C_SEL);
  txt((barH + px(8)) / 2, barH / 2, "<", C_TXT, 1.0f, 4);
  tx = barH + px(14);
#endif
  txt(tx, px(2), title, C_ACC);
  String r = right;
  int b = hal::battery();
  if (b >= 0) r += (r.length() ? "  " : "") + String(b) + "%" + (hal::charging() ? "+" : "");
  if (r.length()) txt(W - px(4), px(2), r, C_DIM, 1.0f, 2);
}

struct FootBtn { const char* label; Key key; };
static const FootBtn* footBtns = nullptr;
static int footN = 0;
static void footer(const char* hint, const FootBtn* btns = nullptr, int n = 0) {
  footBtns = btns; footN = n;
  int y = H - footH;
  cv->fillRect(0, y, W, footH, C_PANEL);
#if HAS_TOUCH
  if (btns) {
    int bw = W / n;
    for (int i = 0; i < n; i++) {
      box(i * bw + px(2), y + px(2), bw - px(4), footH - px(4), C_SEL);
      txt(i * bw + bw / 2, y + footH / 2, btns[i].label, C_TXT, 1.0f, 4);
    }
  }
#else
  txt(px(3), y + px(1), hint, C_DIM);
#endif
}

// ============================================================ list helper
struct ListView { int n = 0, sel = 0, top = 0; };
static int listY0() { return barH + px(3); }
static int listRows() { return max(1, (H - footH - listY0()) / rowH); }
static void listClamp(ListView& l) {
  if (l.n <= 0) { l.sel = l.top = 0; return; }
  l.sel = (l.sel + l.n) % l.n;
  int rows = listRows();
  if (l.sel < l.top) l.top = l.sel;
  if (l.sel >= l.top + rows) l.top = l.sel - rows + 1;
  if (l.top < 0) l.top = 0;
}
static void listMove(ListView& l, int d) { l.sel += d; listClamp(l); dirty = true; }
static void drawList(ListView& l, void (*row)(int i, int x, int y, int w, int h, bool sel)) {
  listClamp(l);
  int rows = listRows(), y = listY0();
  for (int r = 0; r < rows && l.top + r < l.n; r++) {
    int i = l.top + r;
    bool s = (i == l.sel);
    cv->fillRect(0, y, W - px(5), rowH, s ? C_SEL : C_BG);
    row(i, px(5), y, W - px(10), rowH, s);
    y += rowH;
  }
  if (l.n > rows) {                           // scrollbar
    int sh = max(px(6), (H - footH - listY0()) * rows / l.n);
    int sy = listY0() + (H - footH - listY0() - sh) * l.top / max(1, l.n - rows);
    cv->fillRect(W - px(3), sy, px(3), sh, C_ACC);
  }
}
// touch -> row index or -1
static int listHit(ListView& l, int x, int y) {
  if (y < listY0() || y >= listY0() + listRows() * rowH) return -1;
  int i = l.top + (y - listY0()) / rowH;
  return i < l.n ? i : -1;
}

// ============================================================ keying engine
static void setTone(bool on) {
  if (on && S.sidetone && S.volume) hal::toneOn(S.toneHz, S.volume); else hal::toneOff();
  lamp = on; dirty = true;
}

struct Engine {
  morse::Keyer k;
  morse::Decoder d;
  bool tone = false;
  bool uiDit = false, uiDah = false, uiKey = false;   // touch pads
  void reset() {
    k.reset();
    d.reset((float)morse::timing().unit);
    d.adaptive = S.adaptive;
    if (tone) { tone = false; setTone(false); }
  }
  void tick(uint32_t now) {
    d.adaptive = S.adaptive;
    if (!S.adaptive) d.unit = (float)morse::timing().unit;
    bool t = k.update(now, hal::ditDown() || uiDit, hal::dahDown() || uiDah, hal::keyDown() || uiKey);
    if (t != tone) { tone = t; setTone(t); d.key(t, now); }
    d.tick(now);
  }
};

static void padInputs(Engine& e, int padTop) {
  e.uiDit = e.uiDah = e.uiKey = false;
#if HAS_TOUCH
  TouchPt p[5];
  int n = hal::touchPoints(p, 5);
  for (int i = 0; i < n; i++) {
    if (p[i].y < padTop) continue;
    int z = p[i].x * 3 / W;
    bool left = (z == 0), right = (z == 2);
    if (z == 1) e.uiKey = true;
    else if (left) e.uiDit = true;
    else if (right) e.uiDah = true;
  }
#else
  (void)padTop;
#endif
}

static void wrapLines(const String& s, int w, std::vector<String>& out) {
  String line;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\n') { out.push_back(line); line = ""; continue; }
    if (cv->textWidth(line + c) > w) { out.push_back(line); line = ""; }
    line += c;
  }
  out.push_back(line);
}

static const char* keyModeName() { return S.keyMode == 0 ? "IAMBIC-A" : S.keyMode == 1 ? "IAMBIC-B" : "STRAIGHT"; }
static String hdrInfo() { return String(S.wpm) + "wpm " + S.toneHz + "Hz"; }

// ============================================================ forward decls
extern const Screen SC_MENU, SC_KEYER, SC_PLAYER_MENU, SC_PLAYER, SC_TRAIN_MENU, SC_LISTEN, SC_SEND,
                    SC_REF_MENU, SC_REF, SC_SETTINGS, SC_ABOUT, SC_EDIT;

// ============================================================ text editor
static String edBuf, edTitle;
static int edMax = 60;
static void (*edDone)(const String&) = nullptr;
static const char* PICK = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,?/=-+<>@*";   // button-only picker
static int pickIdx = 0;
static int oskPage = 0;
static const char* OSK[3][4] = {
  {"1234567890", "QWERTYUIOP", "ASDFGHJKL.", "ZXCVBNM,?/"},
  {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm=+@"},
  {"<>()'\":;!&", "$_#%^*~|\\{", "[]       ", "          "},
};
static void editOpen(const String& title, const String& init, int maxLen, void (*done)(const String&)) {
  edTitle = title; edBuf = init; edMax = maxLen; edDone = done; pickIdx = 0; oskPage = 0;
  push(&SC_EDIT);
}
static void edFinish(bool ok) {
  auto cb = edDone;
  pop();
  if (ok && cb) cb(edBuf);
}
static void oskGeom(int& x0, int& y0, int& kw, int& kh) {
  kw = W / 10; kh = (H - footH - barH - fh() * 3 - px(10)) / 5;
  x0 = 0; y0 = H - footH - kh * 5 - px(2) + 0;
}
static void edEnter() {}
static void edEv(const Event& e) {
#if HAS_KEYBOARD
  if (e.key == K_OK) { edFinish(true); return; }
  if (e.ch == '\b') { if (edBuf.length()) edBuf.remove(edBuf.length() - 1); dirty = true; return; }
  if (e.key == K_BACK) { edFinish(false); return; }
  if (e.ch >= 32 && e.ch < 127 && (int)edBuf.length() < edMax) { edBuf += e.ch; dirty = true; }
#elif HAS_TOUCH
  if (e.key == K_BACK) { edFinish(false); return; }
  if (e.key == K_TOUCH) {
    int x0, y0, kw, kh; oskGeom(x0, y0, kw, kh);
    if (e.y >= y0 && e.y < y0 + kh * 5) {
      int r = (e.y - y0) / kh, c = e.x / kw;
      if (r < 4) {
        const char* row = OSK[oskPage][r];
        if (c < (int)strlen(row) && row[c] != ' ' && (int)edBuf.length() < edMax) edBuf += row[c];
      } else {                                   // bottom row: SHIFT SYM SPACE DEL OK
        int b = e.x * 5 / W;
        if (b == 0) oskPage = (oskPage == 1) ? 0 : 1;
        else if (b == 1) oskPage = (oskPage == 2) ? 0 : 2;
        else if (b == 2) { if ((int)edBuf.length() < edMax) edBuf += ' '; }
        else if (b == 3) { if (edBuf.length()) edBuf.remove(edBuf.length() - 1); }
        else { edFinish(true); return; }
      }
      dirty = true;
    }
  }
#else   // two-button picker
  int n = strlen(PICK) + 2;                      // + [DEL] + [OK]
  if (e.key == K_DOWN) { pickIdx = (pickIdx + 1) % n; dirty = true; }
  if (e.key == K_UP)   { pickIdx = (pickIdx + n - 1) % n; dirty = true; }
  if (e.key == K_OK) {
    if (pickIdx == n - 1) { edFinish(true); return; }
    if (pickIdx == n - 2) { if (edBuf.length()) edBuf.remove(edBuf.length() - 1); }
    else if ((int)edBuf.length() < edMax) edBuf += PICK[pickIdx];
    dirty = true;
  }
  if (e.key == K_BACK) { edFinish(false); return; }
#endif
}
static void edDraw() {
  header(edTitle.c_str());
  std::vector<String> ln;
  setF(1.0f);
  wrapLines(edBuf + "_", W - px(10), ln);
  int y = barH + px(4);
  int maxL = HAS_TOUCH ? 3 : 4;
  for (int i = max(0, (int)ln.size() - maxL); i < (int)ln.size(); i++) { txt(px(5), y, ln[i], C_TXT); y += fh(); }
#if HAS_KEYBOARD
  footer("Enter=save  Del=erase  `=cancel");
#elif HAS_TOUCH
  int x0, y0, kw, kh; oskGeom(x0, y0, kw, kh);
  for (int r = 0; r < 4; r++) {
    const char* row = OSK[oskPage][r];
    for (int c = 0; c < (int)strlen(row); c++) {
      if (row[c] == ' ') continue;
      box(c * kw + 1, y0 + r * kh + 1, kw - 2, kh - 2, C_PANEL, C_SEL);
      txt(c * kw + kw / 2, y0 + r * kh + kh / 2, String(row[c]), C_TXT, 1.0f, 4);
    }
  }
  const char* bl[5] = {"SHIFT", "SYM", "SPACE", "DEL", "OK"};
  for (int b = 0; b < 5; b++) {
    box(b * W / 5 + 1, y0 + 4 * kh + 1, W / 5 - 2, kh - 2, b == 4 ? C_OK : C_SEL);
    txt(b * W / 5 + W / 10, y0 + 4 * kh + kh / 2, bl[b], b == 4 ? C_BG : C_TXT, 1.0f, 4);
  }
#else
  int n = strlen(PICK);
  String cur = pickIdx < n ? String(PICK[pickIdx] == ' ' ? "[space]" : String(PICK[pickIdx])) : (pickIdx == n ? "[DEL]" : "[OK - save]");
  box(W / 2 - px(60), H / 2, px(120), px(30), C_SEL);
  txt(W / 2, H / 2 + px(15), cur, C_TXT, 1.3f, 4);
  footer("B:next  A:add  hold B:prev");
#endif
}
const Screen SC_EDIT = {"Edit", edEnter, edEv, nullptr, edDraw, false};

// ============================================================ main menu
struct MItem { const char* label; const Screen* scr; };
static const MItem mainItems[] = {
  {"Keyer / Decoder", &SC_KEYER}, {"Player (send text)", &SC_PLAYER_MENU}, {"Trainer (Koch)", &SC_TRAIN_MENU},
  {"Reference charts", &SC_REF_MENU}, {"Settings", &SC_SETTINGS}, {"About", &SC_ABOUT},
};
static ListView mainL;
static void mainRow(int i, int x, int y, int w, int h, bool s) {
  txt(x, y + px(3), mainItems[i].label, s ? C_TXT : C_DIM);
}
static void mainEnter() { mainL.n = sizeof(mainItems) / sizeof(mainItems[0]); }
static void mainEv(const Event& e) {
  if (e.key == K_UP) listMove(mainL, -1);
  else if (e.key == K_DOWN) listMove(mainL, 1);
  else if (e.key == K_OK || e.key == K_RIGHT) push(mainItems[mainL.sel].scr);
  else if (e.key == K_TOUCH) {
    int i = listHit(mainL, e.x, e.y);
    if (i >= 0) { mainL.sel = i; push(mainItems[i].scr); }
  }
}
static void mainDraw() {
  header(APP_NAME);
  drawList(mainL, mainRow);
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"OK", K_OK}};
  footer(HAS_KEYBOARD ? ";/. move  Enter open" : "B:next  A:open", fb, 3);
}
const Screen SC_MENU = {APP_NAME, mainEnter, mainEv, nullptr, mainDraw, true};

// ============================================================ keyer screen
static Engine kE;
static int keyerPadTop() { return H - px(44); }
static void keyerEnter() { kE.reset(); hal::keyerActive(true); }
static void keyerLeave() { kE.reset(); hal::keyerActive(false); hal::toneOff(); }
static void keyerEv(const Event& e) {
  if (e.key == K_BACK && e.ch != '\b') { keyerLeave(); pop(); return; }
  if (e.ch == '\b' && e.key == K_BACK) { kE.d.text = ""; kE.d.n = 0; kE.d.cur[0] = 0; dirty = true; return; }
  if (e.key == K_CHAR) {
    if (e.ch == '=' || e.ch == '+') { if (S.wpm < 45) S.wpm++; }
    if (e.ch == '-' || e.ch == '_') { if (S.wpm > 5) S.wpm--; }
    if (e.ch == ']') { if (S.toneHz < 1500) S.toneHz += 20; }
    if (e.ch == '[') { if (S.toneHz > 300) S.toneHz -= 20; }
    if (S.farnsworth > S.wpm) S.farnsworth = S.wpm;
    dirty = true;
  }
#if HAS_TOUCH
  if (e.key == K_TOUCH && e.y < barH + px(20)) {          // WPM -/+ buttons
    if (e.x > W - px(70) && e.x < W - px(35)) { if (S.wpm > 5) S.wpm--; }
    else if (e.x >= W - px(35)) { if (S.wpm < 45) S.wpm++; }
    if (S.farnsworth > S.wpm) S.farnsworth = S.wpm;
    dirty = true;
  }
#endif
}
static void keyerTick(uint32_t now) {
  padInputs(kE, keyerPadTop());
  kE.tick(now);
  static uint32_t lastCur = 0;
  if (now - lastCur > 60) { lastCur = now; dirty = true; }
}
static void keyerDraw() {
  header("KEYER", hdrInfo());
  int y = barH + px(3);
  txt(px(5), y, keyModeName(), C_DIM, 0.85f);
  if (S.lamp) cv->fillCircle(W - px(14), y + fh() / 2, px(6), lamp ? C_OK : C_PANEL);
  y += fh() + px(2);
  if (S.showDecoded) {
    std::vector<String> ln;
    setF(1.0f);
    wrapLines(kE.d.text, W - px(10), ln);
    int bottom = keyerPadTop() - (HAS_TOUCH ? px(2) : 0) - fh() * 2 - px(4);
    int maxL = max(1, (bottom - y) / fh());
    for (int i = max(0, (int)ln.size() - maxL); i < (int)ln.size(); i++) { txt(px(5), y, ln[i], C_TXT); y += fh(); }
  }
  // pattern being keyed
  String pat; for (int i = 0; kE.d.cur[i]; i++) { pat += kE.d.cur[i] == '.' ? "\xB7" : "-"; pat += ' '; }
  int py = keyerPadTop() - fh() * 2 - px(4);
  String live = String(kE.d.cur);
  txt(px(5), py, live.length() ? live : String(" "), C_ACC, 1.6f);
#if HAS_TOUCH
  int pt = keyerPadTop(), ph = H - pt;
  const char* lb[3] = {S.swapPaddles ? "DAH" : "DIT", "KEY", S.swapPaddles ? "DIT" : "DAH"};
  for (int i = 0; i < 3; i++) {
    bool on = (i == 0 && kE.uiDit) || (i == 1 && kE.uiKey) || (i == 2 && kE.uiDah);
    box(i * W / 3 + px(2), pt, W / 3 - px(4), ph - px(2), on ? C_ACC : C_SEL);
    txt(i * W / 3 + W / 6, pt + ph / 2, lb[i], on ? C_BG : C_TXT, 1.3f, 4);
  }
  box(W - px(70), barH + px(2), px(32), fh() + px(2), C_SEL);  txt(W - px(54), barH + px(2) + fh() / 2 + 1, "-", C_TXT, 1.0f, 4);
  box(W - px(35), barH + px(2), px(32), fh() + px(2), C_SEL);  txt(W - px(19), barH + px(2) + fh() / 2 + 1, "+", C_TXT, 1.0f, 4);
#elif HAS_KEYBOARD
  footer("z/x=dit  ./ =dah  Spc=key  -/= wpm  [] tone  Del=clr");
#else
  footer("A=dit B=dah  hold both=exit");
#endif
}
const Screen SC_KEYER = {"Keyer", keyerEnter, keyerEv, keyerTick, keyerDraw, false};

// ============================================================ player
static String playTxt;
static morse::Player pl;
static bool plTone = false;

static void playerEnter() {
  pl.start(playTxt, 0, S.repeatPlay);
}
static void plStop() { pl.stop(); if (plTone) { plTone = false; setTone(false); } }
static void plAdjust(int d) {
  int w = (int)S.wpm + d;
  if (w < 5 || w > 45) return;
  S.wpm = w; if (S.farnsworth > S.wpm) S.farnsworth = S.wpm;
  int from = max(0, pl.sentIndex() + 1);
  bool wasPaused = pl.paused();
  pl.start(playTxt, from, S.repeatPlay);
  if (wasPaused) pl.pause(true, millis());
  dirty = true;
}
static void playerEv(const Event& e) {
  if (e.key == K_BACK) { plStop(); pop(); return; }
  if (e.key == K_OK) { pl.pause(!pl.paused(), millis()); if (!pl.running()) pl.start(playTxt, 0, S.repeatPlay); dirty = true; }
  if (e.key == K_LEFT) { pl.start(playTxt, 0, S.repeatPlay); dirty = true; }
  if (e.key == K_UP) plAdjust(1);
  if (e.key == K_DOWN) plAdjust(-1);
#if HAS_TOUCH
  if (e.key == K_TOUCH) {
    int z = e.x * 4 / W;
    if (e.y > H - footH - px(4)) {
      if (z == 0) plAdjust(-1); else if (z == 1) { pl.pause(!pl.paused(), millis()); if (!pl.running()) pl.start(playTxt, 0, S.repeatPlay); }
      else if (z == 2) pl.start(playTxt, 0, S.repeatPlay); else plAdjust(1);
      dirty = true;
    }
  }
#endif
}
static void playerTick(uint32_t now) {
  bool t = pl.update(now);
  if (t != plTone) { plTone = t; setTone(t); }
  static int lastIdx = -2;
  if (pl.sentIndex() != lastIdx) { lastIdx = pl.sentIndex(); dirty = true; }
}
static void playerDraw() {
  header("PLAYER", hdrInfo());
  int y = barH + px(4);
  String shown = playTxt;
  int idx = pl.sentIndex();
  std::vector<String> ln;
  setF(1.15f);
  // render text with sent part highlighted (per line)
  String all = shown;
  int pos = 0;
  wrapLines(all, W - px(10), ln);
  for (auto& l : ln) {
    int n = l.length();
    int sent = constrain(idx + 1 - pos, 0, n);
    int xw = 0;
    String a = l.substring(0, sent), b = l.substring(sent);
    setF(1.15f);
    cv->setTextDatum((lgfx::textdatum::textdatum_t)0);
    cv->setTextColor(C_OK); cv->drawString(a, px(5), y);
    xw = cv->textWidth(a);
    cv->setTextColor(C_TXT); cv->drawString(b, px(5) + xw, y);
    y += fh() + px(1);
    pos += n;
    if (y > H - footH - fh()) break;
  }
  if (S.lamp) cv->fillCircle(W - px(12), barH + px(10), px(6), lamp ? C_OK : C_PANEL);
  static const FootBtn fb[] = {{"-WPM", K_DOWN}, {"PAUSE", K_OK}, {"RESTART", K_LEFT}, {"+WPM", K_UP}};
  footer(HAS_KEYBOARD ? "Enter=pause ;=faster .=slower ,=restart" : "A=pause  B:slower  hold B:faster");
  if (!pl.running() && !pl.paused()) txt(W / 2, H - footH - fh() - px(2), "-- done --  OK=replay", C_DIM, 0.9f, 1);
  (void)fb;
#if HAS_TOUCH
  {
    const char* lb[4] = {"-WPM", pl.paused() ? "PLAY" : "PAUSE", "RESTART", "+WPM"};
    int yy = H - footH;
    for (int i = 0; i < 4; i++) {
      box(i * W / 4 + px(2), yy + px(2), W / 4 - px(4), footH - px(4), C_SEL);
      txt(i * W / 4 + W / 8, yy + footH / 2, lb[i], C_TXT, 1.0f, 4);
    }
  }
#endif
}
const Screen SC_PLAYER = {"Player", playerEnter, playerEv, playerTick, playerDraw, false};

void playText(const String& t) {
  playTxt = morse::expand(t);
  if (stk[sp - 1] != &SC_PLAYER) push(&SC_PLAYER);
  else { pl.start(playTxt, 0, S.repeatPlay); dirty = true; }
}

// ---- player menu (memories, generators, edit)
struct PItem { String label; int id; };
static std::vector<PItem> pItems;
static ListView pL;
static int pEditSlot = -1;
static void pMemEdited(const String& s) { if (pEditSlot >= 0) memSet(pEditSlot, s); }
static void pmEnter() {
  pItems.clear();
  for (int i = 0; i < 4; i++) {
    String m = morse::expand(memGet(i));
    if (m.length() > 22) m = m.substring(0, 21) + "~";
    pItems.push_back({"M" + String(i + 1) + ": " + m, i});
  }
  pItems.push_back({"Random groups", 10});
  pItems.push_back({"Random words", 11});
  pItems.push_back({"Random callsigns", 12});
  pItems.push_back({"Your callsign x3", 13});
#if HAS_KEYBOARD || HAS_TOUCH || HAS_BUTTONS
  for (int i = 0; i < 4; i++) pItems.push_back({"Edit M" + String(i + 1), 20 + i});
  pItems.push_back({"Type & send...", 30});
#endif
  pL.n = pItems.size();
}
static void pmRow(int i, int x, int y, int w, int h, bool s) { txt(x, y + px(3), pItems[i].label, s ? C_TXT : C_DIM); }
static void pmActivate(int i) {
  int id = pItems[i].id;
  if (id < 4) { playText(memGet(id)); }
  else if (id == 10) { String t; String set = morse::kochSet(S.kochLesson); for (int g = 0; g < 8; g++) t += morse::randomGroup(set, 5) + " "; playText(t); }
  else if (id == 11) { String t; for (int g = 0; g < 8; g++) t += morse::randomWord() + " "; playText(t); }
  else if (id == 12) { String t; for (int g = 0; g < 6; g++) t += morse::randomCallsign() + " "; playText(t); }
  else if (id == 13) { playText("{CALL} {CALL} {CALL}"); }
  else if (id >= 20 && id < 24) { pEditSlot = id - 20; editOpen("Edit M" + String(id - 19), memGet(id - 20), 80, pMemEdited); }
  else if (id == 30) { pEditSlot = -1; editOpen("Type & send", "", 80, [](const String& s) { playText(s); }); }
}
static void pmEv(const Event& e) {
  if (e.key == K_UP) listMove(pL, -1);
  else if (e.key == K_DOWN) listMove(pL, 1);
  else if (e.key == K_OK || e.key == K_RIGHT) pmActivate(pL.sel);
  else if (e.key == K_BACK) pop();
  else if (e.key == K_TOUCH) { int i = listHit(pL, e.x, e.y); if (i >= 0) { pL.sel = i; pmActivate(i); } }
}
static void pmDraw() {
  header("PLAYER");
  drawList(pL, pmRow);
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"OK", K_OK}};
  footer(HAS_KEYBOARD ? ";/. move  Enter play  ` back" : "B:next  A:play  hold A:back", fb, 3);
}
const Screen SC_PLAYER_MENU = {"Player", pmEnter, pmEv, nullptr, pmDraw, true};

// ============================================================ trainer
static ListView tL;
static const char* tItems[] = {"Listen: copy groups", "Send: key the character", "Lesson / group size > Settings"};
static void trRow(int i, int x, int y, int w, int h, bool s) { txt(x, y + px(3), tItems[i], s ? C_TXT : C_DIM); }
static void trEnter() { tL.n = 2; }
static void trEv(const Event& e) {
  if (e.key == K_UP) listMove(tL, -1);
  else if (e.key == K_DOWN) listMove(tL, 1);
  else if (e.key == K_OK || e.key == K_RIGHT) push(tL.sel == 0 ? &SC_LISTEN : &SC_SEND);
  else if (e.key == K_BACK) pop();
  else if (e.key == K_TOUCH) { int i = listHit(tL, e.x, e.y); if (i >= 0) { tL.sel = i; push(i == 0 ? &SC_LISTEN : &SC_SEND); } }
}
static void trDraw() {
  header("TRAINER", "lesson " + String(S.kochLesson));
  drawList(tL, trRow);
  txt(px(5), H - footH - fh() * 2 - px(4), "Koch chars: " + morse::kochSet(S.kochLesson), C_ACC, 0.85f);
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"OK", K_OK}};
  footer("B:next  A:open", fb, 3);
}
const Screen SC_TRAIN_MENU = {"Trainer", trEnter, trEv, nullptr, trDraw, true};

// ---- listen & reveal
static String lsGrp;
static int lsState = 0;     // 0 playing, 1 waiting, 2 reveal
static morse::Player lsP;
static bool lsTone = false;
static void lsNext() {
  lsGrp = morse::randomGroup(morse::kochSet(S.kochLesson), S.groupSize);
  lsP.start(lsGrp, 0, false);
  lsState = 0; dirty = true;
}
static void lsEnter() { lsNext(); }
static void lsLeave() { lsP.stop(); if (lsTone) { lsTone = false; setTone(false); } }
static void lsEv(const Event& e) {
  if (e.key == K_BACK) { lsLeave(); pop(); return; }
  if (e.key == K_OK) { if (lsState == 1) lsState = 2; else if (lsState == 2) lsNext(); dirty = true; }
  if (e.key == K_LEFT) { lsP.start(lsGrp, 0, false); lsState = 0; dirty = true; }
  if (e.key == K_UP && S.kochLesson < 40) { S.kochLesson++; lsNext(); }
  if (e.key == K_DOWN && S.kochLesson > 2) { S.kochLesson--; lsNext(); }
#if HAS_TOUCH
  if (e.key == K_TOUCH) {
    if (e.y > H - footH - px(4)) {
      int z = e.x * 4 / W;
      if (z == 0) { if (S.kochLesson > 2) { S.kochLesson--; lsNext(); } }
      else if (z == 1) { lsP.start(lsGrp, 0, false); lsState = 0; }
      else if (z == 2) { if (lsState == 1) lsState = 2; else if (lsState == 2) lsNext(); }
      else { if (S.kochLesson < 40) { S.kochLesson++; lsNext(); } }
      dirty = true;
    } else { if (lsState == 1) lsState = 2; else if (lsState == 2) lsNext(); dirty = true; }
  }
#endif
}
static void lsTick(uint32_t now) {
  bool t = lsP.update(now);
  if (t != lsTone) { lsTone = t; setTone(t); }
  if (lsState == 0 && !lsP.running() && !t) { lsState = 1; dirty = true; }
}
static void lsDraw() {
  header("LISTEN", "lesson " + String(S.kochLesson));
  String big;
  if (lsState == 2) big = lsGrp; else for (unsigned i = 0; i < lsGrp.length(); i++) big += "? ";
  txt(W / 2, H / 2 - px(10), big, lsState == 2 ? C_OK : C_ACC, 2.2f, 4);
  if (lsState == 2) {
    String pats;
    for (unsigned i = 0; i < lsGrp.length(); i++) { const char* p = morse::patternFor(lsGrp[i]); if (p) pats += String(p) + "  "; }
    txt(W / 2, H / 2 + px(20), pats, C_DIM, 0.8f, 4);
  }
  txt(W / 2, H - footH - fh() - px(4), lsState == 0 ? "listening..." : lsState == 1 ? "copy it, then OK to reveal" : "OK = next group", C_DIM, 0.9f, 1);
#if HAS_TOUCH
  const char* lb[4] = {"LESSON-", "REPLAY", "NEXT", "LESSON+"};
  int yy = H - footH;
  for (int i = 0; i < 4; i++) {
    box(i * W / 4 + px(2), yy + px(2), W / 4 - px(4), footH - px(4), C_SEL);
    txt(i * W / 4 + W / 8, yy + footH / 2, lb[i], C_TXT, 0.9f, 4);
  }
#else
  footer(HAS_KEYBOARD ? "Enter=reveal/next ,=replay ;/.=lesson" : "A=reveal/next  B:lesson+  hold A:back");
#endif
}
const Screen SC_LISTEN = {"Listen", lsEnter, lsEv, lsTick, lsDraw, false};

// ---- send drill
static Engine sE;
static String sdTarget, sdGot;
static int sdOk = 0, sdTot = 0, sdState = 0;   // 0 waiting, 1 right, 2 wrong
static uint32_t sdUntil = 0;
static void sdNext() {
  sdTarget = morse::randomGroup(morse::kochSet(S.kochLesson), 1);
  sdGot = ""; sdState = 0; sE.d.text = ""; sE.d.n = 0; sE.d.cur[0] = 0; dirty = true;
}
static void sdChar(const char* l) {
  if (l[0] == ' ' || sdState) return;
  sdGot += l;
  if ((int)sdGot.length() >= (int)sdTarget.length()) {
    sdTot++;
    bool ok = sdGot == sdTarget;
    if (ok) sdOk++;
    sdState = ok ? 1 : 2;
    sdUntil = millis() + (ok ? 700 : 1600);
    dirty = true;
  }
}
static void sdEnter() { sE.reset(); sE.d.onChar = sdChar; sdOk = sdTot = 0; hal::keyerActive(true); sdNext(); }
static void sdEv(const Event& e) {
  if (e.key == K_BACK) { sE.reset(); hal::keyerActive(false); hal::toneOff(); pop(); return; }
  if (e.key == K_CHAR && (e.ch == ']' || e.ch == '=') && S.kochLesson < 40) { S.kochLesson++; sdNext(); }
  if (e.key == K_CHAR && (e.ch == '[' || e.ch == '-') && S.kochLesson > 2) { S.kochLesson--; sdNext(); }
}
static void sdTick(uint32_t now) {
  padInputs(sE, H - px(44));
  sE.tick(now);
  if (sdState && (int32_t)(now - sdUntil) >= 0) sdNext();
  static uint32_t lc = 0;
  if (now - lc > 80) { lc = now; dirty = true; }
}
static void sdDraw() {
  header("SEND DRILL", String(sdOk) + "/" + String(sdTot));
  txt(W / 2, barH + px(8), "key this character:", C_DIM, 0.9f, 1);
  txt(W / 2, H / 2 - px(6), sdTarget, sdState == 1 ? C_OK : sdState == 2 ? C_BAD : C_TXT, 3.0f, 4);
  const char* p = morse::patternFor(sdTarget[0]);
  if (sdState == 2 && p) txt(W / 2, H / 2 + px(26), String(p), C_WARN, 1.3f, 4);
  txt(W / 2, H / 2 + px(48) > H - px(60) ? H - px(60) : H / 2 + px(48), String("you: ") + String(sE.d.cur) + " " + sdGot, C_ACC, 1.0f, 4);
#if HAS_TOUCH
  int pt = H - px(44), ph = px(44);
  const char* lb[3] = {"DIT", "KEY", "DAH"};
  for (int i = 0; i < 3; i++) {
    bool on = (i == 0 && sE.uiDit) || (i == 1 && sE.uiKey) || (i == 2 && sE.uiDah);
    box(i * W / 3 + px(2), pt, W / 3 - px(4), ph - px(2), on ? C_ACC : C_SEL);
    txt(i * W / 3 + W / 6, pt + ph / 2, lb[i], on ? C_BG : C_TXT, 1.2f, 4);
  }
#else
  footer(HAS_KEYBOARD ? "key it! -/= lesson  ` back" : "A=dit B=dah  hold both=exit");
#endif
}
const Screen SC_SEND = {"Send", sdEnter, sdEv, sdTick, sdDraw, false};

// ============================================================ reference
static ListView rmL;
static const char* rmItems[] = {"Letters & numbers", "Punctuation", "Prosigns", "Q-codes", "CW abbreviations"};
static std::vector<String> refLines;
static int refTop = 0, refKind = 0;
static void rmRow(int i, int x, int y, int w, int h, bool s) { txt(x, y + px(3), rmItems[i], s ? C_TXT : C_DIM); }
static void rmEnter() { rmL.n = 5; }
static void refBuild(int kind) {
  refLines.clear(); refTop = 0; refKind = kind;
  setF(1.0f);
  if (kind <= 2) {
    std::vector<String> cells;
    for (size_t i = 0; i < morse::TABLE_N; i++) {
      String l = morse::TABLE[i].label;
      bool pro = l[0] == '<';
      bool alnum = !pro && isalnum(l[0]);
      bool want = (kind == 0 && alnum) || (kind == 1 && !pro && !alnum) || (kind == 2 && pro);
      if (want) cells.push_back(l + " " + morse::TABLE[i].pat);
    }
    int cw = cv->textWidth("MMMMMMMMMMMM") ;
    int cols = max(1, (W - px(10)) / cw);
    if (kind == 2) cols = 1;
    for (size_t i = 0; i < cells.size(); i += cols) {
      String ln;
      for (int c = 0; c < cols && i + c < cells.size(); c++) {
        String cell = cells[i + c];
        ln += cell;
        if (c + 1 < cols) while ((int)cv->textWidth(ln) < (c + 1) * (W - px(10)) / cols) ln += ' ';
      }
      refLines.push_back(ln);
    }
  } else if (kind == 3) {
    static const char* Q[] = {"QRG  Your exact frequency?", "QRL  Is the frequency busy?", "QRM  Interference", "QRN  Static / noise",
      "QRO  Increase power", "QRP  Reduce power (low power)", "QRQ  Send faster", "QRS  Send slower", "QRT  Stop sending / shut down",
      "QRU  Anything for me?", "QRV  I am ready", "QRX  Wait / stand by", "QRZ  Who is calling me?", "QSB  Signal fading",
      "QSL  Received & confirmed", "QSO  A contact", "QSY  Change frequency", "QTH  My location is...", "QTR  Correct time"};
    for (auto q : Q) refLines.push_back(q);
  } else {
    static const char* A[] = {"73   Best regards", "88   Love and kisses", "AGN  Again", "ANT  Antenna", "BK   Break", "CQ   Calling any station",
      "CUL  See you later", "DE   From", "DX   Long distance", "ES   And", "FB   Fine business", "GA   Good afternoon", "GE   Good evening",
      "GM   Good morning", "HR   Here", "HW   How copy?", "K    Over / go ahead", "OM   Old man", "PSE  Please", "R    Roger / received",
      "RIG  Radio", "RST  Signal report", "TNX  Thanks", "UR   Your", "WX   Weather", "YL   Young lady"};
    for (auto a : A) refLines.push_back(a);
  }
}
static void rmOpen(int i) { refBuild(i); push(&SC_REF); }
static void rmEv(const Event& e) {
  if (e.key == K_UP) listMove(rmL, -1);
  else if (e.key == K_DOWN) listMove(rmL, 1);
  else if (e.key == K_OK || e.key == K_RIGHT) rmOpen(rmL.sel);
  else if (e.key == K_BACK) pop();
  else if (e.key == K_TOUCH) { int i = listHit(rmL, e.x, e.y); if (i >= 0) { rmL.sel = i; rmOpen(i); } }
}
static void rmDraw() {
  header("REFERENCE");
  drawList(rmL, rmRow);
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"OK", K_OK}};
  footer("B:next  A:open  hold A:back", fb, 3);
}
const Screen SC_REF_MENU = {"Reference", rmEnter, rmEv, nullptr, rmDraw, true};

static int refRows() { return max(1, (H - footH - barH - px(6)) / fh()); }
static void refEv(const Event& e) {
  int rows = refRows(), mx = max(0, (int)refLines.size() - rows);
  if (e.key == K_BACK) pop();
  else if (e.key == K_DOWN) { refTop = min(mx, refTop + 1); dirty = true; }
  else if (e.key == K_UP)   { refTop = max(0, refTop - 1); dirty = true; }
  else if (e.key == K_RIGHT || e.key == K_OK) { refTop = min(mx, refTop + rows - 1); dirty = true; }
  else if (e.key == K_LEFT) { refTop = max(0, refTop - rows + 1); dirty = true; }
}
static void refDraw() {
  header(rmItems[refKind]);
  int y = barH + px(4), rows = refRows();
  for (int i = refTop; i < (int)refLines.size() && i < refTop + rows; i++) { txt(px(5), y, refLines[i], i & 1 ? C_DIM : C_TXT); y += fh(); }
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"PAGE", K_RIGHT}};
  footer("B:down  hold B:up  A:page", fb, 3);
}
const Screen SC_REF = {"Ref", nullptr, refEv, nullptr, refDraw, true};

// ============================================================ settings
enum { T_U8, T_U16, T_BOOL, T_ENUM, T_ACT };
struct SItem { const char* name; int type; void* ptr; int mn, mx, step; const char* const* names; int act; };
static const char* const KEYMODES[] = {"Iambic A", "Iambic B", "Straight"};
static SItem sItems[] = {
  {"Speed (WPM)", T_U8, &S.wpm, 5, 45, 1, nullptr, 0},
  {"Farnsworth (WPM)", T_U8, &S.farnsworth, 5, 45, 1, nullptr, 0},
  {"Tone (Hz)", T_U16, &S.toneHz, 300, 1500, 10, nullptr, 0},
  {"Volume", T_U8, &S.volume, 0, 10, 1, nullptr, 0},
  {"Sidetone", T_BOOL, &S.sidetone, 0, 1, 1, nullptr, 0},
  {"Key mode", T_ENUM, &S.keyMode, 0, 2, 1, KEYMODES, 0},
  {"Swap paddles", T_BOOL, &S.swapPaddles, 0, 1, 1, nullptr, 0},
  {"Dah weight", T_U8, &S.weight, 25, 45, 1, nullptr, 0},
  {"Adaptive decoder", T_BOOL, &S.adaptive, 0, 1, 1, nullptr, 0},
  {"Show decoded text", T_BOOL, &S.showDecoded, 0, 1, 1, nullptr, 0},
  {"Key lamp", T_BOOL, &S.lamp, 0, 1, 1, nullptr, 0},
  {"Koch lesson", T_U8, &S.kochLesson, 2, 40, 1, nullptr, 0},
  {"Group size", T_U8, &S.groupSize, 1, 10, 1, nullptr, 0},
  {"Player repeat", T_BOOL, &S.repeatPlay, 0, 1, 1, nullptr, 0},
  {"Brightness", T_U8, &S.brightness, 1, 10, 1, nullptr, 0},
  {"Flip screen", T_BOOL, &S.flip, 0, 1, 1, nullptr, 0},
  {"Dim after (min)", T_U8, &S.dimMin, 0, 30, 1, nullptr, 0},
  {"Serial echo", T_BOOL, &S.serialEcho, 0, 1, 1, nullptr, 0},
#if EXT_DIT_PIN >= 0
  {"GPIO paddles", T_BOOL, &S.extKey, 0, 1, 1, nullptr, 0},
#endif
  {"Callsign", T_ACT, nullptr, 0, 0, 0, nullptr, 1},
#if HAS_TOUCH && !USE_M5
  {"Calibrate touch", T_ACT, nullptr, 0, 0, 0, nullptr, 2},
#endif
  {"Reset defaults", T_ACT, nullptr, 0, 0, 0, nullptr, 3},
};
static const int N_SET = sizeof(sItems) / sizeof(sItems[0]);
static ListView sL;
static bool confirmReset = false;

static int getV(const SItem& s) { return s.type == T_U16 ? *(uint16_t*)s.ptr : *(uint8_t*)s.ptr; }
static void setV(const SItem& s, int v) { if (s.type == T_U16) *(uint16_t*)s.ptr = v; else *(uint8_t*)s.ptr = v; }
static String valStr(const SItem& s) {
  int v = getV(s);
  switch (s.type) {
    case T_BOOL: return v ? "ON" : "OFF";
    case T_ENUM: return s.names[v];
    case T_ACT:  return s.act == 1 ? String(S.callsign) : (s.act == 3 && confirmReset ? "press again" : ">");
    default:
      if (s.ptr == &S.weight) return String(v / 10) + "." + String(v % 10);
      if (s.ptr == &S.farnsworth && v >= S.wpm) return "off";
      if (s.ptr == &S.dimMin && v == 0) return "never";
      return String(v);
  }
}
static void sAdjust(int d) {
  SItem& s = sItems[sL.sel];
  if (s.type == T_ACT) return;
  int v = getV(s) + d * s.step;
  if (s.type == T_BOOL || s.type == T_ENUM) { int n = s.mx - s.mn + 1; v = s.mn + ((getV(s) - s.mn + d + n) % n); }
  v = constrain(v, s.mn, s.mx);
  setV(s, v);
  if (S.farnsworth > S.wpm) S.farnsworth = S.wpm;
  hal::applySettings();
  dirty = true;
}
static void callEdited(const String& s) {
  String t = s; t.trim(); t.toUpperCase();
  strlcpy(S.callsign, t.c_str(), sizeof(S.callsign));
}
static void sActivate() {
  SItem& s = sItems[sL.sel];
  if (s.type != T_ACT) { sAdjust(1); return; }
  if (s.act == 1) editOpen("Callsign", S.callsign, 12, callEdited);
  else if (s.act == 2) { hal::calibrateTouch(); dirty = true; }
  else if (s.act == 3) {
    if (!confirmReset) { confirmReset = true; dirty = true; return; }
    settingsDefaults(); touchCalClear(); confirmReset = false; hal::applySettings(); dirty = true;
  }
}
static void sEnter() { sL.n = N_SET; confirmReset = false; }
static void sEv(const Event& e) {
  if (e.key != K_OK) { if (e.key != K_TOUCH) confirmReset = false; }
  if (e.key == K_UP) listMove(sL, -1);
  else if (e.key == K_DOWN) listMove(sL, 1);
  else if (e.key == K_LEFT) sAdjust(-1);
  else if (e.key == K_RIGHT) sAdjust(1);
  else if (e.key == K_OK) sActivate();
  else if (e.key == K_BACK) { settingsSave(); pop(); }
  else if (e.key == K_TOUCH) {
    int i = listHit(sL, e.x, e.y);
    if (i >= 0) {
      sL.sel = i; dirty = true;
      if (sItems[i].type == T_ACT) sActivate();
      else sAdjust(e.x < W / 2 ? -1 : 1);
    }
  }
}
static void sRow(int i, int x, int y, int w, int h, bool s) {
  txt(x, y + px(3), sItems[i].name, s ? C_TXT : C_DIM);
  String v = valStr(sItems[i]);
#if HAS_TOUCH
  if (sItems[i].type != T_ACT) v = "<  " + v + "  >";
#endif
  txt(x + w, y + px(3), v, s ? C_ACC : C_DIM, 1.0f, 2);
}
static void sDraw() {
  header("SETTINGS", hdrInfo());
  drawList(sL, sRow);
  static const FootBtn fb[] = {{"UP", K_UP}, {"DOWN", K_DOWN}, {"-", K_LEFT}, {"+", K_RIGHT}};
  footer(HAS_KEYBOARD ? ";/. move  ,/ adjust  ` save+back" : "B:next  A:change  hold A:save+back", fb, 4);
}
const Screen SC_SETTINGS = {"Settings", sEnter, sEv, nullptr, sDraw, true};

// ============================================================ about
static int aboutPage = 0;                 // 0 info, 1 donate (QR)
static void aEnter() { aboutPage = 0; }
static void aEv(const Event& e) {
  if (e.key == K_BACK) { pop(); return; }
  if (e.key == K_OK || e.key == K_RIGHT || e.key == K_LEFT || e.key == K_DOWN || e.key == K_UP || e.key == K_TOUCH) {
    aboutPage ^= 1; dirty = true;
  }
}
static void drawQR(int x, int y, int m) {
  int q = m * 2;                                           // white quiet zone
  cv->fillRect(x, y, QR_N * m + q * 2, QR_N * m + q * 2, 0xFFFF);
  for (int r = 0; r < QR_N; r++)
    for (int c = 0; c < QR_N; c++)
      if ((QR_ROWS[r] >> (QR_N - 1 - c)) & 1) cv->fillRect(x + q + c * m, y + q + r * m, m, m, 0x0000);
}
static void aDraw() {
  header(aboutPage ? "DONATE" : "ABOUT", aboutPage ? "2/2" : "1/2");
  if (aboutPage == 0) {
    int y = barH + px(5), maxY = H - footH - fh();
    txt(W / 2, y, APP_NAME, C_ACC, 1.4f, 1); y += fh() * 1.4f + px(3);
    txt(W / 2, y, String("V ") + APP_VERSION + " " + APP_YEAR, C_TXT, 1.0f, 1); y += fh() + px(1);
    txt(W / 2, y, String("Developed By ") + APP_DEV, C_TXT, 1.0f, 1); y += fh() + px(1);
    txt(W / 2, y, String("blog: ") + APP_BLOG, C_ACC, 0.78f, 1); y += fh() * 0.78f + px(3);
    if (y < maxY) { txt(W / 2, y, String(TARGET_LABEL) + "  Call: " + S.callsign, C_DIM, 0.85f, 1); y += fh() * 0.85f + px(1); }
    if (y < maxY) txt(W / 2, y, String("Heap ") + String(ESP.getFreeHeap() / 1024) + " KB  " + keyModeName(), C_DIM, 0.85f, 1);
    footer(HAS_TOUCH ? "tap = donate page" : HAS_KEYBOARD ? "Enter = donate page  ` back" : "A = donate page  hold A back");
  } else {
    int availH = H - footH - barH - px(6);
    int m = max(1, availH / (QR_N + 4));
    int qw = (QR_N + 4) * m, qx = px(6), qy = barH + px(3) + (availH - qw) / 2;
    drawQR(qx, qy, m);
    int tx = qx + qw + px(8), tw = W - tx - px(4);
    std::vector<String> ln;
    String body = String("Support the project\n") + APP_DONATE + "\nThank you!";
    if (tw < px(70)) {                                     // very narrow: text under the QR not possible, centre QR only
      tx = px(4); tw = W - px(8);
    }
    setF(0.75f);
    wrapLines(body, tw, ln);
    int y = qy + px(4);
    for (auto& l : ln) { txt(tx, y, l, l.startsWith("paypal") ? C_OK : C_TXT, 0.75f); y += fh() * 0.75f + px(2); }
    footer(HAS_TOUCH ? "tap = back to info" : "any key = info  ` back");
  }
}
const Screen SC_ABOUT = {"About", aEnter, aEv, nullptr, aDraw, false};

// ============================================================ dispatcher
static void dispatch(Event e) {
  const Screen* s = stk[sp - 1];
  hal::wake();
#if HAS_TOUCH
  if (e.key == K_TOUCH) {
    if (hit(e.x, e.y, 0, 0, barH + px(8), barH)) e = {K_BACK, 0, 0, 0};
    else if (s->nav && footBtns && e.y >= H - footH) {
      int i = constrain(e.x * footN / W, 0, footN - 1);
      e = {footBtns[i].key, 0, 0, 0};
    }
  }
#endif
  if (s->ev) s->ev(e);
  // pop is handled inside screens; main menu BACK does nothing
}

static uint32_t lastDraw = 0;

void begin() {
  hal::createCanvas();
  layout();
  sp = 0;
  push(&SC_MENU);
  dirty = true;
}

void update() {
  uint32_t now = millis();
  Event e;
  while (hal::pollEvent(e)) dispatch(e);
  const Screen* s = stk[sp - 1];
  if (s->tick) s->tick(now);

  // idle dim
  if (S.dimMin && now - hal::lastInputMs() > (uint32_t)S.dimMin * 60000UL && !kE.tone) hal::dim(true);

  if (dirty && now - lastDraw >= 30) {
    lastDraw = now; dirty = false;
    layout();
    cv->fillScreen(C_BG);
    s->draw();
    hal::present();
  }
}

}  // namespace ui
