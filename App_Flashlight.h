#pragma once
#define App_Flashlight_h

#include "AppBase.h"

class AppFlashlight : public AppBase {
private:
    bool isOn;
    unsigned long lastBlink;

public:
    AppFlashlight() : AppBase("FLASHLIGHT", TFT_YELLOW) {
        isOn = false;
        lastBlink = 0;
    }

    void start() override {
        isOn = false;
        drawUI();
    }

    void loop() override {
        // Nothing needed in loop
    }

    void touch(uint16_t x, uint16_t y) override {
        // Toggle button
        if (x > 60 && x < 180 && y > 100 && y < 180) {
            isOn = !isOn;
            digitalWrite(27, isOn ? HIGH : LOW);
            drawUI();
        }

        // Exit button (top right)
        if (x > 190 && x < 230 && y > 5 && y < 25) {
            closeCurrentApp();
        }
    }

private:
    void drawUI() {
        tft.fillScreen(TFT_BLACK);

        // Title bar
        tft.fillRect(0, 0, 240, 30, TFT_DARKGREY);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("Flashlight", 10, 5);

        // Exit button
        tft.fillRect(190, 5, 40, 20, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", 200, 10);

        // Main button
        tft.fillRoundRect(60, 100, 120, 80, 10, isOn ? TFT_GREEN : TFT_RED);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(3);
        tft.drawString(isOn ? "ON" : "OFF", 95, 130);

        // Status text
        tft.setTextSize(1);
        tft.drawString(isOn ? "Light is ON" : "Light is OFF", 85, 200);
    }
};
REGISTER_APP(AppFlashlight);
