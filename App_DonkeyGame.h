#pragma once

#include "AppBase.h"

class DonkeyBAS : public AppBase {
private:
    // Game constants
    const int ROAD_LEFT = 60;
    const int ROAD_RIGHT = 180;
    const int ROAD_CENTER = 120;
    const int CAR_Y = 200;
    const int DONKEY_START_Y = 30;

    // Game state
    int carLane;        // 0 = left, 1 = right
    int donkeyLane;
    int donkeyY;
    bool donkeyActive;
    bool gameRunning;
    bool explosion;
    int explosionFrame;

    // Score
    int playerScore;
    int donkeyScore;
    int highScore;

    // Timing
    unsigned long lastDonkeySpawn;
    unsigned long lastExplosionTime;
    unsigned long lastFrameTime;
    int roadOffset;

    // UI positions
    const int exitBtnX = 190, exitBtnY = 5, exitBtnW = 40, exitBtnH = 20;
    const int startBtnX = 70, startBtnY = 100, startBtnW = 100, startBtnH = 40;

    void drawTitleBar() {
        tft.fillRect(0, 0, 240, 30, TFT_NAVY);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("DONKEY.BAS", 5, 5);
        tft.drawString("(c) 1981 Microsoft", 5, 18);

        // Exit button
        tft.fillRect(exitBtnX, exitBtnY, exitBtnW, exitBtnH, TFT_RED);
        tft.drawString("EXIT", exitBtnX + 12, exitBtnY + 5);
    }

    void drawScores() {
        // Player score (left side)
        tft.setTextColor(TFT_CYAN);
        tft.setTextSize(2);
        tft.drawString("YOU", 10, 60);
        tft.setTextSize(3);
        tft.setTextColor(TFT_WHITE);
        tft.drawString(String(playerScore), 15, 85);

        // Donkey score (right side)
        tft.setTextColor(TFT_YELLOW);
        tft.setTextSize(2);
        tft.drawString("DK", 205, 60);
        tft.setTextSize(3);
        tft.setTextColor(TFT_WHITE);
        tft.drawString(String(donkeyScore), 210, 85);

        // High score center bottom
        tft.setTextSize(1);
        tft.setTextColor(TFT_GREEN);
        tft.drawString("HIGH: " + String(highScore), 85, 230);
    }

    void drawRoad() {
        // Road background
        tft.fillRect(ROAD_LEFT, 30, ROAD_RIGHT - ROAD_LEFT, 200, TFT_DARKGREY);

        // Road edges
        tft.drawLine(ROAD_LEFT, 30, ROAD_LEFT, 230, TFT_WHITE);
        tft.drawLine(ROAD_RIGHT, 30, ROAD_RIGHT, 230, TFT_WHITE);

        // Center line (dashed, animated)
        tft.drawLine(ROAD_CENTER, 30, ROAD_CENTER, 230, TFT_YELLOW);
        for(int y = 30 + roadOffset; y < 230; y += 20) {
            tft.drawLine(ROAD_CENTER - 2, y, ROAD_CENTER + 2, y, TFT_YELLOW);
        }

        // Lane markers
        int laneCenter = ROAD_LEFT + (ROAD_RIGHT - ROAD_LEFT) / 4;
        tft.drawLine(laneCenter, 30, laneCenter, 230, TFT_WHITE);
        laneCenter = ROAD_RIGHT - (ROAD_RIGHT - ROAD_LEFT) / 4;
        tft.drawLine(laneCenter, 30, laneCenter, 230, TFT_WHITE);
    }

    void drawCar() {
        int carX;
        if(carLane == 0) {
            carX = ROAD_LEFT + 15;
        } else {
            carX = ROAD_CENTER + 15;
        }

        // Car body
        tft.fillRect(carX, CAR_Y, 30, 15, TFT_RED);
        tft.fillRect(carX + 5, CAR_Y - 5, 20, 5, TFT_RED);

        // Windows
        tft.fillRect(carX + 7, CAR_Y - 4, 6, 4, TFT_CYAN);
        tft.fillRect(carX + 17, CAR_Y - 4, 6, 4, TFT_CYAN);

        // Wheels
        tft.fillCircle(carX + 5, CAR_Y + 15, 3, TFT_BLACK);
        tft.fillCircle(carX + 25, CAR_Y + 15, 3, TFT_BLACK);

        // Headlights
        tft.fillCircle(carX + 28, CAR_Y + 3, 2, TFT_YELLOW);
        tft.fillCircle(carX + 28, CAR_Y + 10, 2, TFT_YELLOW);
    }

    void drawDonkey() {
        if(!donkeyActive) return;

        int donkeyX;
        if(donkeyLane == 0) {
            donkeyX = ROAD_LEFT + 12;
        } else {
            donkeyX = ROAD_CENTER + 12;
        }

        // Donkey body
        tft.fillRect(donkeyX, donkeyY, 35, 25, TFT_BROWN);

        // Donkey head
        tft.fillRect(donkeyX + 25, donkeyY - 8, 12, 12, TFT_BROWN);

        // Ears
        tft.fillRect(donkeyX + 28, donkeyY - 15, 3, 8, TFT_BROWN);
        tft.fillRect(donkeyX + 34, donkeyY - 15, 3, 8, TFT_BROWN);

        // Eyes
        tft.fillCircle(donkeyX + 30, donkeyY - 4, 2, TFT_WHITE);
        tft.fillCircle(donkeyX + 35, donkeyY - 4, 2, TFT_WHITE);
        tft.fillCircle(donkeyX + 30, donkeyY - 4, 1, TFT_BLACK);
        tft.fillCircle(donkeyX + 35, donkeyY - 4, 1, TFT_BLACK);

        // Nose
        tft.fillCircle(donkeyX + 37, donkeyY - 2, 2, TFT_BLACK);

        // Tail
        tft.drawLine(donkeyX - 3, donkeyY + 10, donkeyX - 8, donkeyY + 5, TFT_BROWN);

        // Legs
        tft.fillRect(donkeyX + 5, donkeyY + 20, 5, 8, TFT_BROWN);
        tft.fillRect(donkeyX + 25, donkeyY + 20, 5, 8, TFT_BROWN);
    }

    void drawExplosion() {
        if(!explosion) return;

        int carX;
        if(carLane == 0) {
            carX = ROAD_LEFT + 15;
        } else {
            carX = ROAD_CENTER + 15;
        }

        // Explosion animation frames
        if(explosionFrame < 3) {
            tft.fillCircle(carX + 15, CAR_Y + 7, 20, TFT_RED);
            tft.fillCircle(carX + 15, CAR_Y + 7, 15, TFT_ORANGE);
            tft.fillCircle(carX + 15, CAR_Y + 7, 10, TFT_YELLOW);
        } else if(explosionFrame < 6) {
            // Scattered parts (like the original!)
            for(int i = 0; i < 8; i++) {
                int offsetX = random(-30, 30);
                int offsetY = random(-20, 20);
                tft.fillCircle(carX + 15 + offsetX, CAR_Y + 7 + offsetY, 2, TFT_RED);
            }
        }

        // "BOOM!" text (just like original)
        tft.setTextSize(2);
        tft.setTextColor(TFT_RED);
        tft.drawString("BOOM!", 10, 150);
    }

    void drawGameOver() {
        tft.fillRect(0, 100, 240, 80, TFT_BLACK);
        tft.drawRect(0, 100, 240, 80, TFT_WHITE);

        tft.setTextColor(TFT_RED);
        tft.setTextSize(2);
        tft.drawString("GAME OVER", 70, 120);

        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("Final Score: " + String(playerScore), 80, 150);
        tft.drawString("Donkey Wins!", 80, 165);

        tft.setTextColor(TFT_GREEN);
        tft.drawString("Tap to play again", 70, 185);
    }

    void drawStartScreen() {
        tft.fillScreen(TFT_BLACK);

        tft.setTextColor(TFT_YELLOW);
        tft.setTextSize(2);
        tft.drawString("DONKEY.BAS", 65, 50);

        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("Original 1981 Game by", 55, 85);
        tft.drawString("Bill Gates & Neil Konzen", 45, 100);

        tft.drawString("Press SPACE to change lanes", 40, 140);
        tft.drawString("Avoid the donkeys!", 65, 155);
        tft.drawString("Get points as you pass them!", 40, 170);

        tft.fillRoundRect(startBtnX, startBtnY + 40, startBtnW, startBtnH, 10, TFT_GREEN);
        tft.setTextColor(TFT_BLACK);
        tft.drawString("START", startBtnX + 32, startBtnY + 52);

        // Draw sample car and donkey
        carLane = 0;
        drawCar();
        donkeyLane = 1;
        donkeyY = 80;
        drawDonkey();
    }

    void resetGame() {
        playerScore = 0;
        donkeyScore = 0;
        carLane = 0;
        donkeyActive = false;
        explosion = false;
        gameRunning = true;
        donkeyY = DONKEY_START_Y;
        roadOffset = 0;
        lastDonkeySpawn = millis();
    }

    void spawnDonkey() {
        if(!donkeyActive && gameRunning && !explosion) {
            donkeyLane = random(0, 2);
            donkeyY = DONKEY_START_Y;
            donkeyActive = true;
        }
    }

    void updateDonkey() {
        if(!donkeyActive || !gameRunning) return;

        // Move donkey down the road
        donkeyY += 3;

        // Check if donkey reached bottom (missed)
        if(donkeyY > 230) {
            donkeyActive = false;
            playerScore++;
            if(playerScore > highScore) {
                highScore = playerScore;
            }
            // Show "Donkey loses!" message (like original)
            tft.setTextSize(1);
            tft.setTextColor(TFT_GREEN);
            tft.drawString("Donkey loses!", ROAD_RIGHT + 5, donkeyY - 10);
            delay(500);
            // Redraw that area
            tft.fillRect(ROAD_RIGHT + 5, donkeyY - 15, 60, 15, TFT_BLACK);
            return;
        }

        // Check collision
        int carX = (carLane == 0) ? ROAD_LEFT + 15 : ROAD_CENTER + 15;
        int donkeyX = (donkeyLane == 0) ? ROAD_LEFT + 12 : ROAD_CENTER + 12;

        if(donkeyLane == carLane &&
            abs(donkeyY - CAR_Y) < 25 &&
            abs(donkeyX - carX) < 35) {
            // COLLISION!
            donkeyActive = false;
        explosion = true;
        explosionFrame = 0;
        donkeyScore++;
        lastExplosionTime = millis();

        // Play "boom" sound effect through PC speaker (ESP32 compatible)
        // Using tone() if your board supports it
        // tone(SPEAKER_PIN, 100, 200);
            }
    }

    void changeLane() {
        if(!gameRunning || explosion) return;
        carLane = !carLane;  // Toggle between 0 and 1
    }

public:
    DonkeyBAS() : AppBase("DONKEY", TFT_BROWN) {
        highScore = 0;
        resetGame();
        gameRunning = false;
        randomSeed(millis());
    }

    void start() override {
        drawStartScreen();
        gameRunning = false;
    }

    void loop() override {
        if(!gameRunning && !explosion) {
            delay(50);
            return;
        }

        // Animate road
        roadOffset = (roadOffset + 2) % 20;

        // Spawn donkeys periodically (every 2-3 seconds)
        if(!donkeyActive && gameRunning && !explosion &&
            millis() - lastDonkeySpawn > random(2000, 3500)) {
            spawnDonkey();
        lastDonkeySpawn = millis();
            }

            if(gameRunning && !explosion) {
                updateDonkey();
            }

            // Handle explosion animation
            if(explosion) {
                unsigned long now = millis();
                if(now - lastExplosionTime > 100) {
                    explosionFrame++;
                    lastExplosionTime = now;

                    if(explosionFrame >= 8) {
                        explosion = false;
                        if(donkeyScore >= 5) {  // Game ends after 5 hits (like original feel)
                            gameRunning = false;
                        } else {
                            // Reset car position, continue
                            carLane = 0;
                        }
                    }
                }
            }

            // Draw everything
            tft.fillScreen(TFT_BLACK);
            drawTitleBar();
            drawScores();
            drawRoad();
            drawCar();
            drawDonkey();

            if(explosion) {
                drawExplosion();
            }

            if(!gameRunning && !explosion && donkeyScore > 0) {
                drawGameOver();
            }

            delay(30);  // Smooth gameplay
    }

    void touch(uint16_t x, uint16_t y) override {
        // Exit button
        if(x > exitBtnX && x < (exitBtnX + exitBtnW) &&
            y > exitBtnY && y < (exitBtnY + exitBtnH)) {
            closeCurrentApp();
        return;
            }

            // Start button or restart
            if(!gameRunning && !explosion) {
                if((x > startBtnX && x < (startBtnX + startBtnW) &&
                    y > startBtnY + 40 && y < (startBtnY + 40 + startBtnH)) ||
                    (x > 0 && x < 240)) {  // Tap anywhere to start
                        resetGame();
                        gameRunning = true;
                        donkeyActive = false;
                        explosion = false;
                        return;
                    }
            }

            // Game controls - tap anywhere to change lanes (like SPACE bar)
            if(gameRunning && !explosion) {
                changeLane();
            }
    }
};

REGISTER_APP(DonkeyBAS);
