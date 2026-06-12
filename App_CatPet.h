#pragma once
#define App_CatPet_h

#include "AppBase.h"

class AppCatPet : public AppBase {
private:
    int hunger;
    int happiness;
    int energy;
    unsigned long lastUpdate;

public:
    AppCatPet() : AppBase("CAT PET", TFT_PURPLE) {
        hunger = 50;
        happiness = 50;
        energy = 50;
        lastUpdate = 0;
    }

    void start() override {
        hunger = 50;
        happiness = 50;
        energy = 50;
        lastUpdate = millis();
        drawUI();
    }

    void loop() override {
        // Update stats every 5 seconds
        if (millis() - lastUpdate > 5000) {
            hunger = max(0, hunger - 2);
            happiness = max(0, happiness - 1);
            energy = max(0, energy - 1);
            lastUpdate = millis();
            drawUI();
        }
    }

    void touch(uint16_t x, uint16_t y) override {
        // Feed button
        if (x > 20 && x < 100 && y > 180 && y < 220) {
            hunger = min(100, hunger + 20);
            happiness = min(100, happiness + 5);
            drawUI();
        }

        // Play button
        if (x > 120 && x < 200 && y > 180 && y < 220) {
            happiness = min(100, happiness + 15);
            energy = max(0, energy - 10);
            drawUI();
        }

        // Sleep button
        if (x > 20 && x < 100 && y > 230 && y < 270) {
            energy = min(100, energy + 30);
            drawUI();
        }

        // Medicine button
        if (x > 120 && x < 200 && y > 230 && y < 270) {
            hunger = min(100, hunger + 10);
            happiness = min(100, happiness + 10);
            energy = min(100, energy + 10);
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
        tft.drawString("Cat Pet", 10, 5);

        // Exit button
        tft.fillRect(190, 5, 40, 20, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", 200, 10);

        // Cat face
        tft.fillCircle(120, 100, 40, TFT_ORANGE);
        tft.fillCircle(100, 90, 8, TFT_WHITE);
        tft.fillCircle(140, 90, 8, TFT_WHITE);
        tft.fillCircle(100, 90, 4, TFT_BLACK);
        tft.fillCircle(140, 90, 4, TFT_BLACK);
        tft.fillCircle(120, 115, 6, TFT_PINK);
        for(int i = 0; i < 6; i++) {
            tft.drawLine(120 + (i-3)*4, 120, 120 + (i-3)*4, 125, TFT_BLACK);
        }

        // Ears
        tft.fillTriangle(85, 70, 75, 45, 100, 65, TFT_ORANGE);
        tft.fillTriangle(155, 70, 165, 45, 140, 65, TFT_ORANGE);

        // Stats
        tft.setTextSize(1);
        tft.setTextColor(TFT_RED);
        tft.drawString("Hunger:", 20, 150);
        drawBar(80, 150, hunger);

        tft.setTextColor(TFT_GREEN);
        tft.drawString("Happy:", 20, 165);
        drawBar(80, 165, happiness);

        tft.setTextColor(TFT_BLUE);
        tft.drawString("Energy:", 20, 180);
        drawBar(80, 180, energy);

        // Buttons
        tft.fillRoundRect(20, 200, 80, 30, 5, TFT_GREEN);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("FEED", 45, 210);

        tft.fillRoundRect(120, 200, 80, 30, 5, TFT_YELLOW);
        tft.drawString("PLAY", 145, 210);

        tft.fillRoundRect(20, 240, 80, 30, 5, TFT_BLUE);
        tft.drawString("SLEEP", 40, 250);

        tft.fillRoundRect(120, 240, 80, 30, 5, TFT_PURPLE);
        tft.drawString("MEDIC", 142, 250);
    }

    void drawBar(int x, int y, int value) {
        tft.fillRect(x, y, 100, 10, TFT_DARKGREY);
        tft.fillRect(x, y, value, 10, TFT_GREEN);

        // Color code based on value
        if(value < 30) tft.fillRect(x, y, value, 10, TFT_RED);
        else if(value < 70) tft.fillRect(x, y, value, 10, TFT_YELLOW);
        else tft.fillRect(x, y, value, 10, TFT_GREEN);
    }
};
REGISTER_APP(AppCatPet);
