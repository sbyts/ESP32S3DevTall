#pragma once

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "../config/config.h"

class LGFX_GC9A01 : public lgfx::LGFX_Device {
    lgfx::Panel_GC9A01 _panel_instance;
    lgfx::Bus_SPI      _bus_instance;

public:
    LGFX_GC9A01() {
        {
            auto cfg = _bus_instance.config();
            cfg.spi_host    = SPI2_HOST;
            cfg.spi_mode    = 3;        // ОБОВ'ЯЗКОВО Mode 3 для плат із R8 (CS -> GND)
            cfg.freq_write  = 10000000; // 10 MHz
            cfg.freq_read   = 10000000;
            cfg.spi_3wire   = false;
            cfg.use_lock    = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk    = TFT_SCLK_PIN;
            cfg.pin_mosi    = TFT_MOSI_PIN;
            cfg.pin_miso    = -1;
            cfg.pin_dc      = TFT_DC_PIN;
            _bus_instance.config(cfg);
            _panel_instance.setBus(&_bus_instance);
        }
        {
            auto cfg = _panel_instance.config();
            cfg.pin_cs           = -1;          // Вимкнено! На платі запаяний резистор R8 (CS підтягнуто до GND)
            cfg.pin_rst          = TFT_RST_PIN; // Апаратний Reset на GPIO 14
            cfg.pin_busy         = -1;
            cfg.panel_width      = TFT_WIDTH;
            cfg.panel_height     = TFT_HEIGHT;
            cfg.offset_x         = 0;
            cfg.offset_y         = 0;
            cfg.offset_rotation  = 0;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits  = 1;
            cfg.readable         = false;
            cfg.invert           = true;
            cfg.rgb_order        = false;
            cfg.dlen_16bit       = false;
            cfg.bus_shared       = false;
            _panel_instance.config(cfg);
        }
        setPanel(&_panel_instance);
    }
};

class DisplayManager {
public:
    bool begin();
    void runHardwareTestStep();

private:
    LGFX_GC9A01 _tft;
    LGFX_Sprite _canvas{&_tft};
    bool        _spriteReady = false;
    uint32_t    _lastFrameMs = 0;
    uint32_t    _frameCount  = 0;
};