#include "hal.h"
#include "settings.h"

#if defined(BOARD_CARDPUTER)
  #include <M5Cardputer.h>
#endif
#if defined(BOARD_CYD24)
  #include "board_cyd24.h"
  #define SPK_PIN 26
  #include "driver/i2s.h"              // built-in DAC mode (Arduino core 2.x)
  #define HAVE_DAC_AUDIO 1
#endif
#if !USE_M5
  static LGFX_Board lcd;
#endif

namespace hal {

// ------------------------------------------------------------------ display
lgfx::LGFX_Device& display() {
#if USE_M5
  return M5.Display;
#else
  return lcd;
#endif
}

static lgfx::LGFX_Sprite* cv = nullptr;
lgfx::LGFX_Sprite& canvas() { return *cv; }

void createCanvas() {
  auto& d = display();
  if (cv) { cv->deleteSprite(); delete cv; }
  cv = new lgfx::LGFX_Sprite(&d);
  int w = d.width(), h = d.height();
  cv->setColorDepth(16);
  if (w * h > 120000) cv->setPsram(true);
  if (!cv->createSprite(w, h)) {            // low RAM fallback: 8-bit canvas
    cv->setPsram(false);
    cv->setColorDepth(8);
    cv->createSprite(w, h);
  }
}

void present() { if (cv) cv->pushSprite(0, 0); }

static bool dimmed = false;
static uint32_t lastIn = 0;
static uint8_t curRot = 255;

void applySettings() {
  auto& d = display();
#if defined(BOARD_TAB5)
  const uint8_t baseRot = 3;           // same as Z4DCube Player
#else
  const uint8_t baseRot = 1;
#endif
  uint8_t rot = S.flip ? (baseRot ^ 2) : baseRot;
  if (rot != curRot) {
    curRot = rot;
    d.setRotation(rot);
    if (d.width() < d.height()) d.setRotation(0);   // always landscape
    if (cv) createCanvas();
  }
  d.setBrightness(dimmed ? 12 : (uint8_t)(S.brightness * 25));
}
void dim(bool on) { if (dimmed != on) { dimmed = on; display().setBrightness(on ? 12 : (uint8_t)(S.brightness * 25)); } }
uint32_t lastInputMs() { return lastIn; }
void wake() { lastIn = millis(); dim(false); }

// ------------------------------------------------------------------- input
static Event q[24];
static uint8_t qh = 0, qt = 0;
static void push(Key k, char ch = 0, int16_t x = 0, int16_t y = 0) {
  uint8_t n = (qt + 1) % 24;
  if (n == qh) return;
  q[qt] = {k, ch, x, y};
  qt = n;
  lastIn = millis();
}
bool pollEvent(Event& e) {
  if (qh == qt) return false;
  e = q[qh];
  qh = (qh + 1) % 24;
  return true;
}

static bool gDit = false, gDah = false, gKey = false, kActive = false;
bool ditDown() { return gDit; }
bool dahDown() { return gDah; }
bool keyDown() { return gKey; }
void keyerActive(bool on) { kActive = on; }

int touchPoints(TouchPt* p, int max) {
#if HAS_TOUCH
  int n = 0;
  #if USE_M5
  int c = M5.Touch.getCount();
  for (int i = 0; i < c && n < max; i++) {
    auto d = M5.Touch.getDetail(i);
    if (d.isPressed()) p[n++] = {(int16_t)d.x, (int16_t)d.y};
  }
  #else
  int32_t x, y;
  if (lcd.getTouch(&x, &y) && n < max) p[n++] = {(int16_t)x, (int16_t)y};
  #endif
  return n;
#else
  (void)p; (void)max;
  return 0;
#endif
}

void calibrateTouch() {
#if HAS_TOUCH && !USE_M5
  uint16_t cal[8] = {0};
  lcd.fillScreen(0);
  lcd.setTextColor(0xFFFF, 0);
  lcd.setFont(&lgfx::fonts::Font2);
  lcd.drawCenterString("Touch the arrow corners", lcd.width() / 2, lcd.height() / 2 - 8);
  lcd.calibrateTouch(cal, (uint16_t)0xFFFF, (uint16_t)0x0000, (uint8_t)(max(lcd.width(), lcd.height()) >> 3));
  lcd.setTouchCalibrate(cal);
  touchCalSave(cal);
#endif
}

#if HAS_KEYBOARD
static std::vector<char> heldPrev;
static bool enterPrev = false, delPrev = false;
static bool held(const std::vector<char>& v, char c) {
  for (char x : v) if (tolower(x) == c) return true;
  return false;
}
static void pollKeyboard() {
  auto& kb = M5Cardputer.Keyboard;
  static std::vector<char> now;
  if (kb.isChange()) {
    now.clear();
    bool en = false, dl = false;
    if (kb.isPressed()) {
      auto st = kb.keysState();
      now = st.word;
      en = st.enter;
      dl = st.del;
    }
    for (char c : now) {
      if (held(heldPrev, tolower(c))) continue;       // only new presses
      switch (c) {
        case ';': push(K_UP, c); break;
        case '.': push(K_DOWN, c); break;
        case ',': push(K_LEFT, c); break;
        case '/': push(K_RIGHT, c); break;
        case '`': push(K_BACK, 0); break;
        default:  push(K_CHAR, c); break;
      }
    }
    if (en && !enterPrev) push(K_OK, '\n');
    if (dl && !delPrev) push(K_BACK, '\b');
    enterPrev = en; delPrev = dl;
    heldPrev = now;
    gDit = held(now, 'z') || held(now, 'x');
    gDah = held(now, '.') || held(now, '/');
    gKey = held(now, ' ') || held(now, ',');
  }
}
#endif

static bool prevTouch = false;
static uint32_t bothSince = 0;
static bool bothFired = false;

void update() {
#if defined(BOARD_CARDPUTER)
  M5Cardputer.update();
  #if HAS_KEYBOARD
  pollKeyboard();
  #endif
#elif USE_M5
  M5.update();
#endif

#if HAS_BUTTONS
  bool a = M5.BtnA.isPressed(), b = M5.BtnB.isPressed();
  gDit = a; gDah = b; gKey = false;
  uint32_t now = millis();
  if (a && b) {
    if (!bothSince) bothSince = now;
    else if (!bothFired && now - bothSince >= (kActive ? 1500u : 600u)) { push(K_BACK); bothFired = true; }
  } else { bothSince = 0; bothFired = false; }
  if (a || b) lastIn = now;
  if (!kActive) {
    if (M5.BtnA.wasClicked()) push(K_OK);
    if (M5.BtnB.wasClicked()) push(K_DOWN);
    if (M5.BtnA.wasHold())    push(K_BACK);
    if (M5.BtnB.wasHold())    push(K_UP);
  }
#endif

#if HAS_TOUCH
  TouchPt p[5];
  int n = touchPoints(p, 5);
  if (n > 0 && !prevTouch) push(K_TOUCH, 0, p[0].x, p[0].y);
  prevTouch = n > 0;
  if (n > 0) lastIn = millis();
#endif

#if EXT_DIT_PIN >= 0
  if (S.extKey) {
    static bool init = false;
    if (!init) { pinMode(EXT_DIT_PIN, INPUT_PULLUP); pinMode(EXT_DAH_PIN, INPUT_PULLUP); init = true; }
    bool d = !digitalRead(EXT_DIT_PIN), h = !digitalRead(EXT_DAH_PIN);
    #if !HAS_KEYBOARD && !HAS_BUTTONS
    gDit = d; gDah = h;
    #else
    gDit = gDit || d; gDah = gDah || h;
    #endif
    if (d || h) lastIn = millis();
  }
#endif
}

// ------------------------------------------------------------------- audio
#if !USE_M5 && defined(SPK_PIN)
static bool ledcReady = false;
#endif
#if HAVE_DAC_AUDIO
static volatile bool dacBusy = false;
static const uint8_t* dacWav = nullptr;
static size_t dacLen = 0;

static void dacTask(void*) {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 6;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) == ESP_OK) {
    i2s_set_pin(I2S_NUM_0, nullptr);                       // DAC pins GPIO25 / GPIO26
    i2s_set_dac_mode(I2S_DAC_CHANNEL_BOTH_EN);
    const int16_t* s = (const int16_t*)(dacWav + 44);
    size_t total = (dacLen - 44) / 2;
    uint16_t buf[512];
    for (size_t i = 0; i < total;) {
      size_t n = min<size_t>(256, total - i);
      for (size_t k = 0; k < n; k++) {
        uint16_t v = (uint16_t)((s[i + k] / 2) + 32768);   // half amplitude, unsigned
        buf[2 * k] = v; buf[2 * k + 1] = v;
      }
      size_t wr = 0;
      i2s_write(I2S_NUM_0, buf, n * 4, &wr, portMAX_DELAY);
      i += n;
    }
    memset(buf, 0, sizeof(buf));
    for (int z = 0; z < 4; z++) { size_t wr; i2s_write(I2S_NUM_0, buf, sizeof(buf), &wr, portMAX_DELAY); }
    i2s_driver_uninstall(I2S_NUM_0);
  }
  dacBusy = false;
  vTaskDelete(nullptr);
}
#endif

void playSplashSound(const uint8_t* wav, size_t len) {
#if USE_M5
  M5.Speaker.setVolume(200);
  M5.Speaker.playWav(wav, len, 1, 0, true);
#elif HAVE_DAC_AUDIO
  dacWav = wav; dacLen = len; dacBusy = true;
  xTaskCreatePinnedToCore(dacTask, "splashSnd", 4096, nullptr, 3, nullptr, 0);
#else
  (void)wav; (void)len;
#endif
}

void splashSoundFinish() {
#if HAVE_DAC_AUDIO
  uint32_t t0 = millis();
  while (dacBusy && millis() - t0 < 4000) delay(5);
#elif USE_M5
  uint32_t t0 = millis();
  while (M5.Speaker.isPlaying() && millis() - t0 < 4000) delay(5);
#endif
}

static uint8_t lastVol = 255;
void toneOn(uint16_t hz, uint8_t vol) {
#if USE_M5
  if (vol != lastVol) { M5.Speaker.setVolume(vol * 25); lastVol = vol; }
  M5.Speaker.tone(hz, 60000);
#elif defined(SPK_PIN)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcReady) { ledcAttach(SPK_PIN, 1000, 8); ledcReady = true; }
  ledcWriteTone(SPK_PIN, hz);
  ledcWrite(SPK_PIN, vol * 12);
#else
  if (!ledcReady) { ledcSetup(2, 1000, 8); ledcAttachPin(SPK_PIN, 2); ledcReady = true; }
  ledcWriteTone(2, hz);
  ledcWrite(2, vol * 12);                        // duty = loudness
#endif
#endif
}

void toneOff() {
#if USE_M5
  M5.Speaker.stop();
#elif defined(SPK_PIN)
  if (ledcReady) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWriteTone(SPK_PIN, 0); ledcWrite(SPK_PIN, 0);
#else
    ledcWriteTone(2, 0); ledcWrite(2, 0);
#endif
  }
#endif
}

int battery() {
#if USE_M5
  int v = M5.Power.getBatteryLevel();
  return v < 0 ? -1 : v;
#else
  return -1;
#endif
}
bool charging() {
#if USE_M5
  return M5.Power.isCharging() == m5::Power_Class::is_charging;
#else
  return false;
#endif
}

// -------------------------------------------------------------------- init
void begin() {
#if defined(BOARD_CARDPUTER)
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
#elif USE_M5
  auto cfg = M5.config();
  M5.begin(cfg);
#else
  lcd.init();
  uint16_t cal[8];
  if (touchCalLoad(cal)) lcd.setTouchCalibrate(cal);
  else calibrateTouch();
#endif
  lastIn = millis();
  applySettings();
}

}  // namespace hal
