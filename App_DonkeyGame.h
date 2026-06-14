#pragma once
#include "AppBase.h"

#define CGA_ROAD    0x0000 
#define CGA_CYAN    0x07FF
#define CGA_MAGENTA 0xF81F
#define DONKEY_BROWN 0x9410 // Greyish-brown custom color

class AppDonkey : public AppBase {
private:
    int playerLane; // 0 = left, 1 = right
    int enemyLane;
    float enemyY;
    float gameSpeed;
    int score;
    bool gameOver;
    unsigned long lastFrame;
    uint8_t roadDashOffset;

    int getLaneX(int lane) {
        return lane == 0 ? 60 : 180;
    }

    // Redraws the UI layout components whenever the donkey overwrites them
    void restoreHeaderUI() {
        tft.setTextColor(CGA_MAGENTA);
        tft.setTextSize(2);
        tft.drawString("CGA Racer", 10, 5);

        tft.fillRoundRect(185, 4, 50, 20, 4, TFT_RED);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("CLOSE", 193, 10);
    }

    void drawDonkey(int dX, int dY, uint16_t color) {
        // Smart erase logic: checks if we are drawing inside the Title Bar zone
        if (color == TFT_BLACK) {
            int top = dY;
            int bottom = dY + 30;
            
            // Wipe the area that was occupied
            if (top < 28) {
                int headerH = min(bottom, 28) - max(top, 0);
                tft.fillRect(dX - 12, max(top, 0), 24, headerH, TFT_DARKGREY);
                restoreHeaderUI(); // Cleanly repair text layers
                if (bottom >= 28) tft.drawFastHLine(0, 28, 240, TFT_WHITE);
            }
            if (bottom > 28) {
                int bodyTop = max(top, 28);
                int bodyH = bottom - bodyTop;
                tft.fillRect(dX - 12, bodyTop, 24, bodyH, TFT_BLACK);
            }
            return;
        }

        // Only draw parts of the donkey visible on screen (Y >= 0)
        if (dY + 30 < 0) return;

        // Long Ears
        if (dY >= 0) {
            tft.fillRect(dX - 5, dY, 2, 6, color);
            tft.fillRect(dX + 3, dY, 2, 6, color);
        }
        // Head
        if (dY + 6 >= 0) tft.fillRect(dX - 6, dY + 6, 12, 8, color);
        // Main Muzzle / Nose Detail
        if (dY + 10 >= 0) tft.fillRect(dX - 4, dY + 11, 8, 3, 0xBDD7); 
        // Torso Body
        if (dY + 14 >= 0) tft.fillRect(dX - 9, dY + 14, 18, 14, color);
        // Tail
        if (dY + 28 >= 0) tft.fillRect(dX - 1, dY + 28, 2, 4, color);
    }

    void drawPlayerCar(int cX, int cY, uint16_t color) {
        if (color == TFT_BLACK) {
            tft.fillRect(cX - 22, cY, 44, 45, TFT_BLACK);
            return;
        }
        tft.fillRoundRect(cX - 18, cY, 36, 40, 4, color);
        tft.fillRoundRect(cX - 13, cY + 12, 26, 18, 2, TFT_BLACK); 
        tft.fillRect(cX - 10, cY + 14, 20, 6, 0x559D); 
        tft.fillRoundRect(cX - 22, cY + 2, 6, 12, 2, 0x2104); 
        tft.fillRoundRect(cX - 22, cY + 26, 6, 12, 2, 0x2104); 
        tft.fillRoundRect(cX + 16, cY + 2, 6, 12, 2, 0x2104); 
        tft.fillRoundRect(cX + 16, cY + 26, 6, 12, 2, 0x2104); 
    }

    void resetGame() {
        playerLane = 0;
        gameSpeed = 5.0; // Base speed
        spawnDonkey();
        score = 0;
        gameOver = false;
        roadDashOffset = 0;

        tft.fillRect(0, 30, 240, 290, TFT_BLACK);
        updateScore();
    }

    void spawnDonkey() {
        enemyLane = random(0, 2);
        enemyY = -30; // Spawns cleanly above physical top edge
    }

    void updateRoadLines() {
        roadDashOffset += (int)gameSpeed;
        if (roadDashOffset >= 20) roadDashOffset = 0;

        tft.drawFastVLine(120 - 1, 30, 290, TFT_WHITE);
        tft.drawFastVLine(120, 30, 290, TFT_BLACK);

        for (int y = 30 - roadDashOffset; y < 320; y += 20) {
            if (y > 30) tft.fillRect(120 - 2, y - 8, 4, 8, TFT_BLACK);
            if (y < 312) tft.fillRect(120 - 2, y, 4, 8, TFT_WHITE);
        }
    }

    void updateScore() {
        tft.fillRect(10, 35, 60, 20, TFT_BLACK);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.setCursor(10, 35);
        tft.print(score);
    }

public:
    AppDonkey() : AppBase("DONKEY", CGA_MAGENTA) {}

    void start() override {
        tft.fillScreen(TFT_BLACK);
        tft.fillRect(0, 0, 240, 28, TFT_DARKGREY);
        tft.drawFastHLine(0, 28, 240, TFT_WHITE);
        restoreHeaderUI();

        lastFrame = millis();
        resetGame();
    }

    void loop() override {
        if (gameOver) return;

        if (millis() - lastFrame > 33) {
            lastFrame = millis();

            // Run continuous speed ramping over time (cap at 18.0)
            if (gameSpeed < 30.0) {
                gameSpeed += 0.06;
            }

            updateRoadLines();

            // Erase old Donkey
            drawDonkey(getLaneX(enemyLane), (int)enemyY, TFT_BLACK);
            
            enemyY += gameSpeed; 

            if (enemyY > 320) {
                spawnDonkey();
                score++;
                updateScore();
            }

            // Draw Donkey (Can print over the title frame)
            drawDonkey(getLaneX(enemyLane), (int)enemyY, DONKEY_BROWN); 
            
            // Draw Player Car (FIXED METHOD CALL)
            drawPlayerCar(getLaneX(playerLane), 270, CGA_CYAN);

            // Bounding box checking
            if (enemyLane == playerLane && enemyY + 30 > 270 && enemyY < 310) {
                gameOver = true;
                tft.fillRoundRect(30, 100, 180, 100, 10, 0x18C3);
                tft.drawRoundRect(30, 100, 180, 100, 10, TFT_WHITE);
                tft.setTextColor(TFT_RED);
                tft.setTextSize(3);
                tft.drawString("CRASH", 68, 120);
            }
        }
    }

    void touch(uint16_t x, uint16_t y) override {
        if (x > 180 && x < 240 && y > 0 && y < 30) {
            closeCurrentApp();
            return;
        }

        if (gameOver) {
            resetGame();
        } else {
            // Unconditionally toggle current lane status regardless of click side
            // FIXED METHOD CALL
            drawPlayerCar(getLaneX(playerLane), 270, TFT_BLACK);
            playerLane = (playerLane == 0) ? 1 : 0;
        }
    }
};

REGISTER_APP(AppDonkey);
