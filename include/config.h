#pragma once
// ============================ Z4DCube MorseCode ============================
#define APP_NAME     "Z4DCube MorseCode"
#define APP_VERSION  "2.5"
#define APP_YEAR     "2027"
#define APP_DEV      "Zoom4Develop"
#define APP_BLOG     "www.zoom4develop.blogspot.com"
#define APP_DONATE   "paypal.me/zoom4display"
#ifndef TARGET_LABEL
#define TARGET_LABEL "ESP32"
#endif

#define USE_M5        0
#define HAS_KEYBOARD  0
#define HAS_BUTTONS   0
#define HAS_TOUCH     0
#define EXT_DIT_PIN  -1     // external paddle / key contacts (to GND, internal pull-up)
#define EXT_DAH_PIN  -1

#if defined(BOARD_CARDPUTER)
  #undef USE_M5
  #define USE_M5 1
  #undef HAS_KEYBOARD
  #define HAS_KEYBOARD 1
  #undef EXT_DIT_PIN
  #undef EXT_DAH_PIN
  #define EXT_DIT_PIN 1     // Grove yellow (G1)
  #define EXT_DAH_PIN 2     // Grove white  (G2)
#elif defined(BOARD_STICKS3)
  #undef USE_M5
  #define USE_M5 1
  #undef HAS_BUTTONS
  #define HAS_BUTTONS 1
#elif defined(BOARD_TAB5)
  #undef USE_M5
  #define USE_M5 1
  #undef HAS_TOUCH
  #define HAS_TOUCH 1
#elif defined(BOARD_CYD24)
  #undef HAS_TOUCH
  #define HAS_TOUCH 1
  #undef EXT_DIT_PIN
  #undef EXT_DAH_PIN
  #define EXT_DIT_PIN 22    // free GPIOs on the extension header - check your board
  #define EXT_DAH_PIN 21
#else
  #error "No TARGET_* defined - build with one of the PlatformIO envs"
#endif

#ifndef DEFAULT_CALLSIGN
#define DEFAULT_CALLSIGN "N0CALL"
#endif
