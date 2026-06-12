#pragma once

#include "AppBase.h"

class FlappyBird : public AppBase {
private:
    // Game constants
    const int GRAVITY = 1;
    const int JUMP_POWER = -9;
    const int PIPE_WIDTH = 40;
    const int PIPE_GAP = 90;
    const int PIPE_SPACING = 140;
    const int BIRD_SIZE = 14;
    const int GROUND_Y = 225;

    // Bird
    float birdY;
    float birdVelocity;
    int birdX;
    int birdAngle;

    // Pipes
    struct Pipe {
        int x;
        int gapY;
        bool scored;
    };
    Pipe pipes[3];
    int pipeCount;

    // Game state
    bool isPlaying;
    bool gameOver;
    int score;
    int highScore;
    int frameCount;

    // Animation
    int wingState;
    unsigned long lastWingFlip;

    // UI positions
    const int exitBtnX = 190, exitBtnY = 5, exitBtnW = 40, exitBtnH = 20;
    const int startBtnX = 70, startBtnY = 100, startBtnW = 100, startBtnH = 40;

    void drawTitleBar() {
        tft.fillRect(0, 0, 240, 30, TFT_NAVY);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("FLAPPY BIRD", 10, 5);

        tft.fillRect(exitBtnX, exitBtnY, exitBtnW, exitBtnH, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", exitBtnX + 12, exitBtnY + 5);

        tft.setTextSize(2);
        tft.setTextColor(TFT_YELLOW);
        char scoreStr[10];
        sprintf(scoreStr, "%d", score);
        tft.drawString(scoreStr, 115, 35);

        tft.setTextSize(1);
        tft.setTextColor(TFT_WHITE);
        tft.drawString("BEST: " + String(highScore), 10, 45);
    }

    void drawBird() {
        int birdDrawY = birdY;

        // Rotate bird based on velocity (simplified)
        tft.fillCircle(birdX + BIRD_SIZE/2, birdDrawY + BIRD_SIZE/2, BIRD_SIZE/2, TFT_YELLOW);

        // Eye
        tft.fillCircle(birdX + BIRD_SIZE - 3, birdDrawY + 5, 2, TFT_WHITE);
        tft.fillCircle(birdX + BIRD_SIZE - 3, birdDrawY + 5, 1, TFT_BLACK);

        // Beak
        tft.fillTriangle(birdX + BIRD_SIZE - 2, birdDrawY + 7,
                         birdX + BIRD_SIZE + 3, birdDrawY + 8,
                         birdX + BIRD_SIZE - 2, birdDrawY + 9, TFT_ORANGE);

        // Wing (flapping)
        int wingY = birdDrawY + BIRD_SIZE/2;
        if(wingState == 0) {
            tft.fillTriangle(birdX + 3, wingY,
                             birdX - 5, wingY - 5,
                             birdX + 5, wingY - 2, TFT_DARKGREEN);
        } else {
            tft.fillTriangle(birdX + 3, wingY,
                             birdX - 3, wingY - 3,
                             birdX + 8, wingY - 1, TFT_DARKGREEN);
        }
    }

    void drawPipe(int x, int gapY) {
        // Top pipe
        tft.fillRect(x, 30, PIPE_WIDTH, gapY - PIPE_GAP/2, TFT_GREEN);
        tft.fillRect(x - 5, gapY - PIPE_GAP/2 - 20, PIPE_WIDTH + 10, 20, TFT_DARKGREEN);

        // Bottom pipe
        int bottomPipeY = gapY + PIPE_GAP/2;
        tft.fillRect(x, bottomPipeY, PIPE_WIDTH, GROUND_Y - bottomPipeY, TFT_GREEN);
        tft.fillRect(x - 5, bottomPipeY, PIPE_WIDTH + 10, 20, TFT_DARKGREEN);

        // Pipe highlights
        tft.drawRect(x + 5, 30, 5, gapY - PIPE_GAP/2, TFT_YELLOW);
        tft.drawRect(x + 5, bottomPipeY, 5, GROUND_Y - bottomPipeY, TFT_YELLOW);
    }

    void drawGround() {
        tft.fillRect(0, GROUND_Y, 240, 15, TFT_OLIVE);
        tft.drawLine(0, GROUND_Y, 240, GROUND_Y, TFT_DARKGREEN);

        // Animated ground texture
        for(int i = 0; i < 240; i += 20) {
            tft.fillRect(i + (frameCount % 20), GROUND_Y + 3, 10, 4, TFT_DARKGREEN);
        }
    }

    void drawBackground() {
        // Sky gradient (simplified)
        tft.fillRect(0, 30, 240, GROUND_Y - 30, TFT_SKYBLUE);

        // Clouds
        tft.fillCircle(40 + (frameCount/10) % 200, 50, 12, TFT_WHITE);
        tft.fillCircle(55 + (frameCount/10) % 200, 55, 10, TFT_WHITE);
        tft.fillCircle(25 + (frameCount/10) % 200, 55, 10, TFT_WHITE);

        tft.fillCircle(180 + (frameCount/15) % 200, 70, 15, TFT_WHITE);
        tft.fillCircle(200 + (frameCount/15) % 200, 75, 12, TFT_WHITE);
    }

    void updateBird() {
        birdVelocity += GRAVITY;
        birdY += birdVelocity;

        // Boundaries
        if(birdY < 30) {
            birdY = 30;
            birdVelocity = 0;
        }

        if(birdY > GROUND_Y - BIRD_SIZE) {
            gameOver = true;
            isPlaying = false;
        }
    }

    void updatePipes() {
        for(int i = 0; i < pipeCount; i++) {
            pipes[i].x -= 3;

            // Check for scoring
            if(!pipes[i].scored && pipes[i].x + PIPE_WIDTH < birdX) {
                pipes[i].scored = true;
                score++;
                if(score > highScore) {
                    highScore = score;
                }
            }
        }

        // Remove off-screen pipes and add new ones
        if(pipeCount > 0 && pipes[0].x + PIPE_WIDTH < 0) {
            for(int i = 0; i < pipeCount - 1; i++) {
                pipes[i] = pipes[i + 1];
            }
            pipeCount--;
        }

        // Add new pipe if needed
        if(pipeCount == 0 || pipes[pipeCount - 1].x < 240 - PIPE_SPACING) {
            if(pipeCount < 3) {
                pipes[pipeCount].x = 240;
                pipes[pipeCount].gapY = random(70, 170);
                pipes[pipeCount].scored = false;
                pipeCount++;
            }
        }
    }

    void checkCollision() {
        int birdLeft = birdX;
        int birdRight = birdX + BIRD_SIZE;
        int birdTop = birdY;
        int birdBottom = birdY + BIRD_SIZE;

        for(int i = 0; i < pipeCount; i++) {
            int pipeLeft = pipes[i].x;
            int pipeRight = pipes[i].x + PIPE_WIDTH;
            int gapTop = pipes[i].gapY - PIPE_GAP/2;
            int gapBottom = pipes[i].gapY + PIPE_GAP/2;

            if(birdRight > pipeLeft && birdLeft < pipeRight) {
                if(birdTop < gapTop || birdBottom > gapBottom) {
                    gameOver = true;
                    isPlaying = false;
                }
            }
        }
    }

    void drawStartScreen() {
        tft.fillScreen(TFT_SKYBLUE);
        drawTitleBar();

        tft.setTextColor(TFT_BLACK);
        tft.setTextSize(2);
        tft.drawString("FLAPPY BIRD", 55, 100);

        tft.setTextSize(1);
        tft.drawString("Tap to fly", 85, 140);
        tft.drawString("Avoid the pipes!", 70, 155);

        // Draw a sample bird
        birdX = 50;
        birdY = 150;
        drawBird();

        tft.fillRoundRect(startBtnX, startBtnY + 40, startBtnW, startBtnH, 10, TFT_GREEN);
        tft.setTextColor(TFT_WHITE);
        tft.drawString("START", startBtnX + 32, startBtnY + 52);

        birdX = 120; // Reset bird position for game
    }

    void drawGameOver() {
        tft.fillRect(0, 100, 240, 80, TFT_NAVY);
        tft.drawRect(0, 100, 240, 80, TFT_WHITE);

        tft.setTextColor(TFT_RED);
        tft.setTextSize(2);
        tft.drawString("GAME OVER", 70, 115);

        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(1);
        tft.drawString("Score: " + String(score), 95, 145);
        tft.drawString("Tap to restart", 75, 165);
    }

    void resetGame() {
        birdY = 150;
        birdVelocity = 0;
        score = 0;
        pipeCount = 0;
        frameCount = 0;
        isPlaying = true;
        gameOver = false;

        // Add first pipe
        pipes[0].x = 240;
        pipes[0].gapY = random(70, 170);
        pipes[0].scored = false;
        pipeCount = 1;
    }

public:
    FlappyBird() : AppBase("FLAPPY", TFT_CYAN) {
        birdX = 80;
        highScore = 0;
        isPlaying = false;
        gameOver = false;
        wingState = 0;
        lastWingFlip = 0;
    }

    void start() override {
        drawStartScreen();
    }

    void loop() override {
        if(isPlaying && !gameOver) {
            updateBird();
            updatePipes();
            checkCollision();

            // Wing animation
            if(millis() - lastWingFlip > 100) {
                wingState = !wingState;
                lastWingFlip = millis();
            }

            frameCount++;

            drawBackground();
            for(int i = 0; i < pipeCount; i++) {
                drawPipe(pipes[i].x, pipes[i].gapY);
            }
            drawGround();
            drawBird();
            drawTitleBar();

            delay(25);
        } else if(gameOver) {
            drawBackground();
            for(int i = 0; i < pipeCount; i++) {
                drawPipe(pipes[i].x, pipes[i].gapY);
            }
            drawGround();
            drawBird();
            drawTitleBar();
            drawGameOver();
        }
    }

    void touch(uint16_t x, uint16_t y) override {
        if(x > exitBtnX && x < (exitBtnX + exitBtnW) &&
            y > exitBtnY && y < (exitBtnY + exitBtnH)) {
            closeCurrentApp();
        return;
            }

            if(gameOver) {
                resetGame();
            } else if(!isPlaying) {
                if(x > startBtnX && x < (startBtnX + startBtnW) &&
                    y > startBtnY + 40 && y < (startBtnY + 40 + startBtnH)) {
                    resetGame();
                    } else {
                        resetGame();
                    }
            } else {
                birdVelocity = JUMP_POWER;
            }
    }
};

REGISTER_APP(FlappyBird);
