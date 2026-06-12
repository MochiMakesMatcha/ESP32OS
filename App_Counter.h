#pragma once
#define App_Counter_h

#include "AppBase.h"

class AppCounter : public AppBase {
private:
    int count;

public:
    AppCounter() : AppBase("COUNTER", TFT_GREEN) {
        count = 0;
    }

    void start() override {
        count = 0;
        drawUI();
    }

    void loop() override {
        // Nothing needed
    }

    void touch(uint16_t x, uint16_t y) override {
        // Increment button
        if (x > 20 && x < 100 && y > 80 && y < 160) {
            count++;
            drawUI();
        }

        // Reset button
        if (x > 140 && x < 220 && y > 80 && y < 160) {
            count = 0;
            drawUI();
        }

        // Exit button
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
        tft.drawString("Counter", 10, 5);

        // Exit button
        tft.fillRect(190, 5, 40, 20, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", 200, 10);

        // Counter display
        tft.fillRect(60, 40, 120, 50, TFT_BLUE);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(4);
        String countStr = String(count);
        int xOffset = 90 - (countStr.length() * 12);
        tft.drawString(countStr, xOffset, 50);

        // Buttons
        tft.fillRoundRect(20, 80, 80, 80, 10, TFT_GREEN);
        tft.setTextSize(2);
        tft.drawString("+", 55, 110);

        tft.fillRoundRect(140, 80, 80, 80, 10, TFT_ORANGE);
        tft.drawString("RST", 165, 110);
    }
};
REGISTER_APP(AppCounter);
