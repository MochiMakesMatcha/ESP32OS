#pragma once
#include "AppBase.h"

class AppTRex : public AppBase {
private:
    float rexY, velocity;
    float gameSpeed; // Dynamic speed tracker
    int cactusX;
    int score;
    bool isJumping, gameOver;
    unsigned long lastFrame;
    uint8_t frameCounter;

    struct Dust { int x; int y; };
    Dust dusts[3];

    void drawDino(int x, int y, uint16_t color, bool legState) {
        if (color == TFT_BLACK) {
            tft.fillRect(x - 2, y - 5, 26, 31, TFT_BLACK);
            return;
        }
        tft.fillRoundRect(x, y + 5, 18, 12, 2, color);
        tft.fillRoundRect(x + 10, y, 12, 8, 2, color);
        tft.fillRect(x + 10, y + 7, 5, 5, color);
        tft.fillRect(x + 15, y + 9, 3, 2, color);
        tft.fillRect(x + 18, y + 2, 2, 2, TFT_BLACK);

        if (legState) {
            tft.fillRect(x + 4, y + 15, 3, 6, color);
            tft.fillRect(x + 12, y + 15, 3, 6, color);
        } else {
            tft.fillRect(x + 2, y + 15, 3, 6, color);
            tft.fillRect(x + 10, y + 15, 3, 6, color);
        }
    }

    void drawCactus(int x, uint16_t color) {
        int y = 240;
        if (color == TFT_BLACK) {
            tft.fillRect(x - 5, y - 5, 25, 31, TFT_BLACK);
            return;
        }
        tft.fillRoundRect(x + 5, y, 6, 26, 1, color);
        tft.fillRect(x, y + 7, 5, 4, color);
        tft.fillRect(x, y + 3, 4, 7, color);
        tft.fillRect(x + 10, y + 12, 5, 4, color);
        tft.fillRect(x + 12, y + 8, 4, 7, color);
    }

    void resetGame() {
        rexY = 240.0;
        velocity = 0;
        gameSpeed = 7.0; // Reset to base speed
        cactusX = 240;
        score = 0;
        isJumping = false;
        gameOver = false;
        frameCounter = 0;

        dusts[0] = {100, 263};
        dusts[1] = {180, 268};
        dusts[2] = {240, 265};

        tft.fillRect(0, 30, 240, 290, TFT_BLACK);
        tft.drawLine(0, 261, 240, 261, TFT_WHITE);
        updateScore();
    }

    void updateScore() {
        tft.fillRect(10, 35, 100, 20, TFT_BLACK);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.setCursor(10, 35);
        tft.print((int)score);
    }

public:
    AppTRex() : AppBase("T-REX", TFT_LIGHTGREY) {}

    void start() override {
        tft.fillScreen(TFT_BLACK);
        tft.fillRect(0, 0, 240, 28, TFT_DARKGREY);
        tft.drawFastHLine(0, 28, 240, TFT_WHITE);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("Chrome Run", 10, 5);

        tft.fillRoundRect(185, 4, 50, 20, 4, TFT_RED);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("CLOSE", 193, 10);

        lastFrame = millis();
        resetGame();
    }

    void loop() override {
        if (gameOver) return;

        if (millis() - lastFrame > 33) {
            lastFrame = millis();
            frameCounter++;

            // Gradually ramp speed over time (cap at 16.0)
            if (gameSpeed < 30.0) {
                gameSpeed += 0.05;
            }

            // Passive score increase based on surviving time
            if (frameCounter % 5 == 0) {
                score++;
                updateScore();
            }

            drawDino(40, (int)rexY, TFT_BLACK, false);
            drawCactus(cactusX, TFT_BLACK);

            for (int i = 0; i < 3; i++) {
                tft.drawPixel(dusts[i].x, dusts[i].y, TFT_BLACK);
                dusts[i].x -= (int)(gameSpeed * 0.6);
                if (dusts[i].x < 0) dusts[i].x = 240;
            }

            if (isJumping) {
                velocity += 2;
                rexY += velocity;
                if (rexY >= 240.0) {
                    rexY = 240.0;
                    isJumping = false;
                    velocity = -2;
                }
            }

            cactusX -= (int)gameSpeed;
            if (cactusX < -20) {
                cactusX = 240;
            }

            tft.drawLine(0, 261, 240, 261, TFT_WHITE);
            for (int i = 0; i < 3; i++) {
                tft.drawPixel(dusts[i].x, dusts[i].y, TFT_WHITE);
            }

            drawCactus(cactusX, TFT_GREEN);
            bool currentLegs = (frameCounter / 3) % 2;
            drawDino(40, (int)rexY, TFT_WHITE, currentLegs);

            if (cactusX < 60 && cactusX + 15 > 42) {
                if (rexY + 20 > 240) {
                    gameOver = true;
                    tft.fillRoundRect(30, 100, 180, 100, 10, 0x18C3);
                    tft.drawRoundRect(30, 100, 180, 100, 10, TFT_WHITE);
                    tft.setTextColor(TFT_RED);
                    tft.setTextSize(3);
                    tft.drawString("CRASH", 68, 120);
                }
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
        } else if (!isJumping) {
            isJumping = true;
            velocity = -14.0;
        }
    }
};

REGISTER_APP(AppTRex);
