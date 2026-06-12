#pragma once
#define App_Calculator_h

#include "AppBase.h"

class AppCalculator : public AppBase {
private:
    String input;
    String result;
    char operation;
    float num1, num2;
    bool newNumber;

public:
    AppCalculator() : AppBase("CALCULATOR", TFT_CYAN) {
        input = "";
        result = "";
        operation = 0;
        num1 = 0;
        num2 = 0;
        newNumber = true;
    }

    void start() override {
        input = "";
        result = "";
        operation = 0;
        num1 = 0;
        num2 = 0;
        newNumber = true;
        drawUI();
    }

    void loop() override {}

    void touch(uint16_t x, uint16_t y) override {
        // Exit button
        if (x > 190 && x < 230 && y > 5 && y < 25) {
            closeCurrentApp();
            return;
        }

        // Button grid: 4 columns, 5 rows
        int col = (x - 10) / 55;
        int row = (y - 60) / 45;

        if (col >= 0 && col < 4 && row >= 0 && row < 5) {
            String button = getButton(col, row);
            processButton(button);
            drawUI();
        }
    }

private:
    String getButton(int col, int row) {
        const char* buttons[5][4] = {
            {"7", "8", "9", "/"},
            {"4", "5", "6", "*"},
            {"1", "2", "3", "-"},
            {"0", ".", "=", "+"},
            {"C", "(", ")", "DEL"}
        };
        return String(buttons[row][col]);
    }

    void processButton(String btn) {
        if (btn == "C") {
            input = "";
            result = "";
            operation = 0;
            num1 = 0;
            num2 = 0;
            newNumber = true;
        }
        else if (btn == "DEL") {
            if (input.length() > 0) {
                input.remove(input.length() - 1);
            }
        }
        else if (btn == "=") {
            calculate();
        }
        else if (btn == "+" || btn == "-" || btn == "*" || btn == "/") {
            if (input.length() > 0) {
                if (operation != 0) calculate();
                num1 = input.toFloat();
                operation = btn[0];
                input = "";
                newNumber = true;
            }
        }
        else {
            if (newNumber && (btn == "+" || btn == "-" || btn == "*" || btn == "/")) {
                newNumber = false;
            }
            input += btn;
        }
    }

    void calculate() {
        if (input.length() > 0 && operation != 0) {
            num2 = input.toFloat();
            float res = 0;
            switch(operation) {
                case '+': res = num1 + num2; break;
                case '-': res = num1 - num2; break;
                case '*': res = num1 * num2; break;
                case '/':
                    if (num2 != 0) res = num1 / num2;
                    else res = 0;
                    break;
            }
            result = String(res);
            if (result.indexOf('.') > 0) {
                result = String(res, 2);
            }
            input = result;
            operation = 0;
            newNumber = true;
        }
    }

    void drawUI() {
        tft.fillScreen(TFT_BLACK);

        // Title bar
        tft.fillRect(0, 0, 240, 30, TFT_DARKGREY);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("Calculator", 10, 5);

        // Exit button
        tft.fillRect(190, 5, 40, 20, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", 200, 10);

        // Display
        tft.fillRect(10, 35, 220, 40, TFT_NAVY);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        String display = input.length() > 0 ? input : "0";
        if (display.length() > 18) display = display.substring(0, 18);
        tft.drawString(display, 15, 45);

        // Buttons
        const char* buttons[5][4] = {
            {"7", "8", "9", "/"},
            {"4", "5", "6", "*"},
            {"1", "2", "3", "-"},
            {"0", ".", "=", "+"},
            {"C", "(", ")", "DEL"}
        };

        uint16_t colors[4] = {TFT_LIGHTGREY, TFT_LIGHTGREY, TFT_LIGHTGREY, TFT_ORANGE};

        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 4; col++) {
                int x = 10 + col * 55;
                int y = 80 + row * 45;
                uint16_t color = (col == 3) ? TFT_ORANGE :
                (String(buttons[row][col]) == "C" || String(buttons[row][col]) == "DEL") ? TFT_RED :
                TFT_DARKGREEN;
                tft.fillRoundRect(x, y, 50, 40, 5, color);
                tft.setTextColor(TFT_WHITE);
                tft.setTextSize(2);
                tft.drawString(buttons[row][col], x + 15, y + 12);
            }
        }
    }
};

REGISTER_APP(AppCalculator);
