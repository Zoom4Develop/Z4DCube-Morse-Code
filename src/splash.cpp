// Boot splash: GIF frames (pre-converted to RGB565 at build time) play TWICE,
// the sound effect plays ONCE, starting together with the first frame.
#include "hal.h"
#include "splash.h"
#include "splash_meta.h"      // generated: SPLASH_W/H/N/BG, SPLASH_MS[]

__asm__(
  ".section .rodata.z4dsplash,\"a\"\n"
  ".balign 4\n"
  ".global z4d_frames_start\n"
  "z4d_frames_start:\n"
  ".incbin \"" SPLASH_FRAMES_PATH "\"\n"
  ".global z4d_frames_end\n"
  "z4d_frames_end:\n"
  ".balign 4\n"
  ".global z4d_wav_start\n"
  "z4d_wav_start:\n"
  ".incbin \"" SPLASH_WAV_PATH "\"\n"
  ".global z4d_wav_end\n"
  "z4d_wav_end:\n"
  ".balign 4\n"
  ".text\n");

extern "C" const uint8_t z4d_frames_start[];
extern "C" const uint8_t z4d_frames_end[];
extern "C" const uint8_t z4d_wav_start[];
extern "C" const uint8_t z4d_wav_end[];

namespace splash {

void play() {
  auto& d = hal::display();
  const int W = d.width(), H = d.height();
  float zoom = min((float)W / SPLASH_W, (float)H / SPLASH_H);
  if (zoom < 1.0f) zoom = 1.0f;
  if (zoom > 1.0f && zoom < 1.05f) zoom = 1.0f;
  const int dw = (int)(SPLASH_W * zoom), dh = (int)(SPLASH_H * zoom);
  const int x0 = (W - dw) / 2, y0 = (H - dh) / 2;
  const size_t frameBytes = (size_t)SPLASH_W * SPLASH_H * 2;

  d.fillScreen(SPLASH_BG);
  bool soundStarted = false;

  for (int loop = 0; loop < 2; loop++) {                // GIF plays 2 times
    for (int f = 0; f < SPLASH_N; f++) {
      uint32_t t0 = millis();
      const lgfx::swap565_t* px = (const lgfx::swap565_t*)(z4d_frames_start + f * frameBytes);   // big-endian RGB565
      if (zoom == 1.0f) d.pushImage(x0, y0, SPLASH_W, SPLASH_H, px);
      else d.pushImageRotateZoom(W / 2.0f, H / 2.0f, SPLASH_W / 2.0f, SPLASH_H / 2.0f,
                                 0.0f, zoom, zoom, SPLASH_W, SPLASH_H, px);
      if (!soundStarted) {                                // sound: once, with the first frame
        soundStarted = true;
        hal::playSplashSound(z4d_wav_start, (size_t)(z4d_wav_end - z4d_wav_start));
      }
      while (millis() - t0 < SPLASH_MS[f]) {
        hal::update();
        delay(2);
      }
    }
  }
  hal::splashSoundFinish();
  (void)dh;
}

}  // namespace splash
