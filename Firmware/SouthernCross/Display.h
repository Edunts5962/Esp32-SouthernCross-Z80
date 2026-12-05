#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

class Display : public lgfx::LGFX_Device {
    lgfx::Panel_ILI9341 panel;
    lgfx::Bus_SPI bus;
    lgfx::Light_PWM light;
public:
    Display() {
        auto b = bus.config();
        b.spi_host = SPI2_HOST;
        b.spi_mode = 0;
        b.freq_write = 40000000;
        b.freq_read = 16000000;
        b.pin_sclk = 12;
        b.pin_mosi = 11;
        b.pin_miso = 13;
        b.pin_dc = 46;
        bus.config(b);
        panel.setBus(&bus);
        auto p = panel.config();
        p.pin_cs = 10;
        p.pin_rst = -1;
        p.panel_width = 240;
        p.panel_height = 320;
        p.memory_width = 240;
        p.memory_height = 320;
        p.invert = true;
        p.rgb_order = false;
        panel.config(p);
        auto l = light.config();
        l.pin_bl = 45;
        l.invert = false;
        l.freq = 12000;
        l.pwm_channel = 7;
        light.config(l);
        panel.setLight(&light);
        setPanel(&panel);
    }
};
