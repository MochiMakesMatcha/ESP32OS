#pragma once

#include "AppBase.h"

class DinoJumpGame : public AppBase {
private:
    // Game constants
    const int GROUND_Y = 220;
    const int DINO_X = 50;
    const int DINO_WIDTH = 20;
    const int DINO_HEIGHT = 25;
    const int OBSTACLE_WIDTH = 12;
    const int OBSTACLE_HEIGHT = 20;

    // Game state
    bool isPlaying;
    bool isJumping;
    bool gameOver;
    int score;
    int highScore;

    // Dino physics
    float dinoY;
    float dinoVelocity;
    const float GRAVITY = 0.8;
    const float JUMP_POWER = -12;

    // Obstacle
    int obstacleX;
    int obstacleSpeed;
    int frameCounter;
    int gameSpeed;

    // Animation
    int dinoFrame;
    unsigned long lastFrameTime;

    // UI positions
    const int exitBtnX = 190, exitBtnY = 5, exitBtnW = 40, exitBtnH = 20;
    const int restartBtnX = 70, restartBtnY = 100, restartBtnW = 100, restartBtnH = 40;

    void drawTitleBar() {
        tft.fillRect(0, 0, 240, 30, TFT_DARKGREEN);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("DINO JUMP", 10, 5);

        // Exit button
        tft.fillRect(exitBtnX, exitBtnY, exitBtnW, exitBtnH, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", exitBtnX + 12, exitBtnY + 5);

        // Score display
        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        tft.drawString("SCORE: " + String(score), 10, 35);
        tft.drawString("BEST: " + String(highScore), 10, 50);
    }

    void drawGround() {
        // Draw ground line
        tft.fillRect(0, GROUND_Y, 240, 5, TFT_DARKGREEN);

        // Draw some ground texture (dashes)
        tft.setTextColor(TFT_GREEN);
        for(int i = 0; i < 240; i += 30) {
            tft.fillRect(i + (frameCounter % 30), GROUND_Y - 3, 15, 3, TFT_GREEN);
        }
    }

    void drawDino() {
        int dinoDrawY = dinoY;

        // Simple dinosaur drawing
        tft.fillRect(DINO_X, dinoDrawY, DINO_WIDTH, DINO_HEIGHT, TFT_BLACK);

        // Dino details (eye)
        tft.fillCircle(DINO_X + DINO_WIDTH - 3, dinoDrawY + 5, 2, TFT_WHITE);
        tft.fillCircle(DINO_X + DINO_WIDTH - 3, dinoDrawY + 5, 1, TFT_BLACK);

        // Dino spikes on back (animated)
        if(dinoFrame == 0) {
            tft.fillTriangle(DINO_X + 5, dinoDrawY,
                             DINO_X + 8, dinoDrawY - 5,
                             DINO_X + 11, dinoDrawY, TFT_BLACK);
            tft.fillTriangle(DINO_X + 12, dinoDrawY,
                             DINO_X + 15, dinoDrawY - 5,
                             DINO_X + 18, dinoDrawY, TFT_BLACK);
        } else {
            tft.fillTriangle(DINO_X + 5, dinoDrawY - 3,
                             DINO_X + 8, dinoDrawY - 8,
                             DINO_X + 11, dinoDrawY - 3, TFT_BLACK);
            tft.fillTriangle(DINO_X + 12, dinoDrawY - 3,
                             DINO_X + 15, dinoDrawY - 8,
                             DINO_X + 18, dinoDrawY - 3, TFT_BLACK);
        }

        // Legs (walking animation when not jumping)
        if(!isJumping && isPlaying && !gameOver) {
            if(dinoFrame == 0) {
                tft.fillRect(DINO_X + 3, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
                tft.fillRect(DINO_X + 13, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
            } else {
                tft.fillRect(DINO_X + 1, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
                tft.fillRect(DINO_X + 15, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
            }
        } else {
            tft.fillRect(DINO_X + 3, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
            tft.fillRect(DINO_X + 13, dinoDrawY + DINO_HEIGHT, 4, 5, TFT_BLACK);
        }
    }

    void drawObstacle() {
        // Draw cactus
        tft.fillRect(obstacleX, GROUND_Y - OBSTACLE_HEIGHT, OBSTACLE_WIDTH, OBSTACLE_HEIGHT, TFT_DARKGREEN);
        // Cactus arms
        tft.fillRect(obstacleX - 4, GROUND_Y - OBSTACLE_HEIGHT + 5, 4, 8, TFT_DARKGREEN);
        tft.fillRect(obstacleX + OBSTACLE_WIDTH, GROUND_Y - OBSTACLE_HEIGHT + 10, 4, 6, TFT_DARKGREEN);
    }

    void updatePhysics() {
        if(isJumping) {
            dinoVelocity += GRAVITY;
            dinoY += dinoVelocity;

            // Check if landed
            if(dinoY >= GROUND_Y - DINO_HEIGHT) {
                dinoY = GROUND_Y - DINO_HEIGHT;
                isJumping = false;
                dinoVelocity = 0;
            }

            // Prevent jumping above top
            if(dinoY < 50) {
                dinoY = 50;
                dinoVelocity = 0;
            }
        }
    }

    void updateObstacle() {
        obstacleX -= obstacleSpeed;

        // Reset obstacle when off screen
        if(obstacleX < -OBSTACLE_WIDTH) {
            obstacleX = 240;
            // Increase difficulty over time
            if(gameSpeed < 12) {
                gameSpeed += 0.2;
                obstacleSpeed = gameSpeed;
            }
        }
    }

    void checkCollision() {
        // Simple rectangle collision
        int dinoRight = DINO_X + DINO_WIDTH;
        int dinoBottom = dinoY + DINO_HEIGHT;
        int obstacleRight = obstacleX + OBSTACLE_WIDTH;
        int obstacleBottom = GROUND_Y - OBSTACLE_HEIGHT;

        if(obstacleX < dinoRight && obstacleRight > DINO_X) {
            if(obstacleBottom < dinoBottom && GROUND_Y - OBSTACLE_HEIGHT < dinoBottom) {
                gameOver = true;
                isPlaying = false;
            }
        }
    }

    void updateAnimation() {
        if(millis() - lastFrameTime > 150) {
            dinoFrame = (dinoFrame + 1) % 2;
            lastFrameTime = millis();
        }
    }

    void drawGameUI() {
        tft.fillScreen(TFT_WHITE);
        drawTitleBar();
        drawGround();

        if(isPlaying || gameOver) {
            drawDino();
            drawObstacle();
        }

        if(gameOver) {
            drawGameOver();
        }
    }

    void drawGameOver() {
        // Semi-transparent overlay effect
        tft.fillRect(0, 80, 240, 100, TFT_NAVY);
        tft.drawRect(0, 80, 240, 100, TFT_WHITE);

        tft.setTextColor(TFT_RED);
        tft.setTextSize(2);
        tft.drawString("GAME OVER", 70, 95);

        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("Score: " + String(score), 95, 125);
        tft.drawString("Tap to restart", 75, 145);
    }

    void drawStartScreen() {
        tft.fillScreen(TFT_WHITE);
        drawTitleBar();
        drawGround();

        // Draw static dino
        tft.fillRect(DINO_X, GROUND_Y - DINO_HEIGHT, DINO_WIDTH, DINO_HEIGHT, TFT_BLACK);
        tft.fillCircle(DINO_X + DINO_WIDTH - 3, GROUND_Y - DINO_HEIGHT + 5, 2, TFT_WHITE);

        tft.setTextColor(TFT_BLACK);
        tft.setTextSize(2);
        tft.drawString("DINO JUMP", 70, 100);

        tft.setTextSize(1);
        tft.drawString("Tap screen to jump", 70, 140);
        tft.drawString("Avoid the cacti!", 75, 155);

        tft.fillRoundRect(restartBtnX, restartBtnY + 40, restartBtnW, restartBtnH, 10, TFT_GREEN);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("START GAME", restartBtnX + 18, restartBtnY + 52);
    }

    void resetGame() {
        isPlaying = true;
        gameOver = false;
        isJumping = false;
        score = 0;
        gameSpeed = 5;
        obstacleSpeed = 5;
        dinoY = GROUND_Y - DINO_HEIGHT;
        dinoVelocity = 0;
        obstacleX = 240;
        frameCounter = 0;
        dinoFrame = 0;
    }

public:
    DinoJumpGame() : AppBase("DINO JUMP", TFT_DARKGREEN) {
        resetGame();
        highScore = 0;
        isPlaying = false;
        gameOver = false;
        lastFrameTime = 0;
    }

    void start() override {
        drawStartScreen();
    }

    void loop() override {
        if(isPlaying && !gameOver) {
            // Update game logic
            updatePhysics();
            updateObstacle();
            checkCollision();
            updateAnimation();
            frameCounter++;

            // Update score based on frames (approximately every 10 frames = 1 point)
            if(frameCounter % 10 == 0) {
                score++;
                if(score > highScore) {
                    highScore = score;
                }
            }

            // Redraw game
            drawGameUI();
            delay(20); // Control game speed
        } else if(!isPlaying && !gameOver) {
            // Show start screen (already shown in start())
            delay(50);
        }
    }

    void touch(uint16_t x, uint16_t y) override {
        // Exit button check
        if(x > exitBtnX && x < (exitBtnX + exitBtnW) &&
            y > exitBtnY && y < (exitBtnY + exitBtnH)) {
            closeCurrentApp();
        return;
            }

            if(gameOver) {
                // Restart game on any tap when game over
                resetGame();
                drawGameUI();
            } else if(!isPlaying) {
                // Start game from start screen
                if(x > restartBtnX && x < (restartBtnX + restartBtnW) &&
                    y > restartBtnY + 40 && y < (restartBtnY + 40 + restartBtnH)) {
                    resetGame();
                drawGameUI();
                    } else {
                        // Alternative: tap anywhere to start
                        resetGame();
                        drawGameUI();
                    }
            } else {
                // Make dino jump if on ground
                if(!isJumping && !gameOver) {
                    isJumping = true;
                    dinoVelocity = JUMP_POWER;
                }
            }
    }
};

REGISTER_APP(DinoJumpGame);
