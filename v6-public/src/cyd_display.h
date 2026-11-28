#pragma once
#include <LovyanGFX.hpp>

// LCDWiki E32R28T: display and XPT2046 use separate SPI peripherals.
// Use conservative mode-0 signalling and explicit 240x320 panel geometry.

class CydDisplay : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus_;
#ifdef CYD_PANEL_ILI9341
  lgfx::Panel_ILI9341 panel_;
#define CYD_PANEL_NAME "ILI9341"
#else
  lgfx::Panel_ST7789 panel_;
#define CYD_PANEL_NAME "ST7789"
#endif
public:
  CydDisplay() {
    auto bus = bus_.config();
    bus.spi_host = VSPI_HOST;
    bus.spi_mode = 0;
    bus.freq_write = 10000000;
    bus.freq_read = 4000000;
    bus.pin_sclk = 14;
    bus.pin_mosi = 13;
    bus.pin_miso = 12;
    bus.pin_dc = 2;
    bus_.config(bus);
    panel_.setBus(&bus_);
    auto panel = panel_.config();
    panel.pin_cs = 15;
    panel.pin_rst = -1; // Board LCD reset is wired to EN.
    panel.pin_busy = -1;
    panel.memory_width = panel.panel_width = 240;
    panel.memory_height = panel.panel_height = 320;
    panel.offset_x = panel.offset_y = panel.offset_rotation = 0;
    panel.readable = true;
    panel.bus_shared = false;
    panel_.config(panel);
    setPanel(&panel_);
  }
  using lgfx::LGFX_Device::textWidth;
  int32_t textWidth(const char* text, uint8_t font) {
    return lgfx::LGFX_Device::textWidth(text,lgfx::v1::fontdata[font]);
  }
};

using TFT_eSPI = CydDisplay;
using TFT_eSprite = lgfx::LGFX_Sprite;
