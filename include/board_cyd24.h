#pragma once
// ESP32-2432S024R 2.4" touch board: ILI9341 + XPT2046 on one shared SPI bus,
// backlight GPIO27, speaker amp fed from GPIO26.  (same pins as Z4DCube Player)
#include <LovyanGFX.hpp>

class LGFX_Board : public lgfx::LGFX_Device {
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Panel_ILI9341 _panel;
  lgfx::Touch_XPT2046 _touch;
 public:
  LGFX_Board() {
    auto b = _bus.config();
    b.spi_host = SPI2_HOST; b.freq_write = 40000000; b.freq_read = 16000000;
    b.pin_sclk = 14; b.pin_mosi = 13; b.pin_miso = 12; b.pin_dc = 2;
    _bus.config(b); _panel.setBus(&_bus);
    auto p = _panel.config();
    p.pin_cs = 15; p.pin_rst = -1; p.bus_shared = true;
    _panel.config(p);
    auto l = _light.config(); l.pin_bl = 27; _light.config(l); _panel.setLight(&_light);
    auto t = _touch.config();
    t.spi_host = SPI2_HOST; t.freq = 1000000; t.pin_cs = 33; t.pin_int = 36;
    t.pin_sclk = 14; t.pin_mosi = 13; t.pin_miso = 12; t.bus_shared = true;
    t.x_min = 300; t.x_max = 3900; t.y_min = 200; t.y_max = 3700;
    _touch.config(t); _panel.setTouch(&_touch);
    setPanel(&_panel);
  }
};
