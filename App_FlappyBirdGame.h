#pragma once
#include "AppBase.h"

// Define a slightly nicer sky color
#define TFT_SKY_BLUE 0x559D

class AppFlappy : public AppBase {
private:
    float birdY, velocity;
    int pipeX, pipeGapY;
    int score;
    bool gameOver;
    unsigned long lastFrame;

    // --- SPRITE DRAWING HELPERS ---
    void drawBird(int x, int y, uint16_t color) {
        if (color == TFT_BLACK) {
            // Eraser rect
            tft.fillRect(x - 8, y - 8, 18, 16, TFT_BLACK);
            return;
        }

        // Body (Yellow)
        tft.fillRoundRect(x - 6, y - 6, 12, 12, 3, TFT_YELLOW);
        // Beak (Orange)
        tft.fillTriangle(x + 5, y - 2, x + 5, y + 2, x + 9, y, TFT_ORANGE);
        // Wing (Darker Yellow/White)
        tft.fillRect(x - 4, y - 1, 5, 4, TFT_WHITE);
        // Eye (White/Black)
        tft.fillCircle(x + 3, y - 3, 2, TFT_WHITE);
        tft.fillCircle(x + 3, y - 3, 1, TFT_BLACK);
    }

    void drawPipe(int x, int y_gap, uint16_t color, bool erase) {
        if (erase) {
            tft.fillRect(x - 2, 30, 34, 290, TFT_BLACK); // Sligtly wider erase
            return;
        }

        // Vertical pipe body
        tft.fillRect(x, 30, 30, y_gap - 45, color); // Top
        tft.fillRect(x, y_gap + 45, 30, 320 - (y_gap + 45), color); // Bottom

        // Draw darker edges for 3D effect
        tft.drawRect(x, 30, 30, y_gap - 45, TFT_NAVY);
        tft.drawRect(x, y_gap + 45, 30, 320 - (y_gap + 45), TFT_NAVY);

        // Pipe Lip (slightly wider)
        tft.fillRect(x - 2, y_gap - 45, 34, 10, color);
        tft.drawRect(x - 2, y_gap - 45, 34, 10, TFT_NAVY);
        tft.fillRect(x - 2, y_gap + 35, 34, 10, color);
        tft.drawRect(x - 2, y_gap + 35, 34, 10, TFT_NAVY);
    }

    void resetGame() {
        birdY = 160.0;
        velocity = 0;
        pipeX = 240;
        pipeGapY = 120;
        score = 0;
        gameOver = false;

        // Refresh the game canvas
        tft.fillRect(0, 30, 240, 290, TFT_BLACK);
        updateScore();
        drawBird(40, (int)birdY, TFT_YELLOW); // Initial draw
    }

    void updateScore() {
        tft.fillRect(10, 35, 100, 20, TFT_BLACK); // Clear score area
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.setCursor(10, 35);
        tft.print(score);
    }

public:
    // Icon color set to yellow
    AppFlappy() : AppBase("FLAPPY", 0xFFE0) {}

    void start() override {
        // UI Setup
        tft.fillScreen(TFT_BLACK);
        // Header bar with line
        tft.fillRect(0, 0, 240, 28, TFT_DARKGREY);
        tft.drawFastHLine(0, 28, 240, TFT_WHITE);

        tft.setTextColor(TFT_YELLOW);
        tft.setTextSize(2);
        tft.drawString("Retro Bird", 10, 5);

        // Exit Button (Styled)
        tft.fillRoundRect(185, 4, 50, 20, 4, TFT_RED);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("CLOSE", 193, 10);

        lastFrame = millis();
        resetGame();
    }

    void loop() override {
        if (gameOver) return;

        // Run game logic ~30 fps
        if (millis() - lastFrame > 33) {
            lastFrame = millis();

            // 1. Erase old positions
            drawBird(40, (int)birdY, TFT_BLACK);
            drawPipe(pipeX, pipeGapY, TFT_BLACK, true);

            // 2. Physics & Logic updates
            velocity += 0.8; // Gravity
            birdY += velocity;
            pipeX -= 5; // Faster speed

            // Pipe recycling & scoring
            if (pipeX < -34) {
                pipeX = 240;
                pipeGapY = random(100, 220); // Narrower range for difficulty
                score++;
                updateScore();
            }

            // 3. Draw new positions
            drawPipe(pipeX, pipeGapY, TFT_GREEN, false);
            drawBird(40, (int)birdY, TFT_YELLOW);

            // Collision detection
            // Floor/Ceiling check
            if (birdY > 310 || birdY < 35) gameOver = true;

            // X-axis collision zone
            if (pipeX < 49 && pipeX + 34 > 31) {
                // Y-axis gap checks
                if (birdY - 6 < pipeGapY - 45 + 10 || birdY + 6 > pipeGapY + 35) {
                    gameOver = true;
                }
            }

            if (gameOver) {
                // Game over overlay
                tft.fillRoundRect(30, 100, 180, 100, 10, 0x18C3); // Dark Gray box
                tft.drawRoundRect(30, 100, 180, 100, 10, TFT_WHITE);
                tft.setTextColor(TFT_RED);
                tft.setTextSize(3);
                tft.drawString("CRASH", 68, 120);
                tft.setTextColor(TFT_WHITE);
                tft.setTextSize(1);
                tft.drawString("Tap anywhere to retry", 52, 160);
            }
        }
    }

    void touch(uint16_t x, uint16_t y) override {
        // Exit Button check
        if (x > 180 && x < 240 && y > 0 && y < 30) {
            closeCurrentApp();
            return;
        }

        if (gameOver) {
            resetGame();
        } else {
            velocity = -7.5; // Flap jump strength
        }
    }
};

REGISTER_APP(AppFlappy);
