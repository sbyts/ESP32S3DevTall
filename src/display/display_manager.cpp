#include "display_manager.h"
#include "../system/sys_logger.h"

bool DisplayManager::begin() {
    // Відключаємо GPIO 10 (CS) у високий імпеданс, щоб не конфліктувати з підтяжкою R8 на платі
    pinMode(TFT_CS_PIN, INPUT);

    // Ручний імпульс скидання перед ініціалізацією GC9A01
    pinMode(TFT_RST_PIN, OUTPUT);
    digitalWrite(TFT_RST_PIN, HIGH);
    delay(20);
    digitalWrite(TFT_RST_PIN, LOW);
    delay(50);
    digitalWrite(TFT_RST_PIN, HIGH);
    delay(150);

    bool ok = _tft.init();
    _tft.setRotation(0);

    _tft.fillScreen(TFT_RED);
    delay(400);
    _tft.fillScreen(TFT_GREEN);
    delay(400);
    _tft.fillScreen(TFT_BLUE);
    delay(400);

    _canvas.setPsram(false);
    _canvas.setColorDepth(8);
    _spriteReady = _canvas.createSprite(TFT_WIDTH, TFT_HEIGHT);

    if (_spriteReady) {
        LOG_I("[TFT] GC9A01 (R8-CS mode) ready");
    } else {
        LOG_E("[TFT] Sprite alloc failed!");
    }

    return ok && _spriteReady;
}

void DisplayManager::runHardwareTestStep() {
    if (!_spriteReady) return;

    uint32_t now = millis();
    if (now - _lastFrameMs < 100) return;
    _lastFrameMs = now;

    _canvas.fillSprite(0x101010U);
    _canvas.drawCircle(120, 120, 117, 0xFC5A2CU);
    _canvas.drawCircle(120, 120, 111, 0x00BEFFU);

    _canvas.setTextColor(TFT_WHITE);
    _canvas.setTextDatum(MC_DATUM);
    _canvas.setTextSize(2);
    _canvas.drawString("RIDY CORE OS", 120, 105);
    _canvas.setTextColor(0x00BEFFU);
    _canvas.drawString("GC9A01 ONLINE", 120, 132);

    _canvas.pushSprite(0, 0);
}