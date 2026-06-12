#pragma once

#include "AppBase.h"

// 1. RENAME "AppTemplate" to your actual app class name (e.g., AppGames, AppWeather)
class AppTemplate : public AppBase {
private:
    // ------------------------------------
    // APP VARIABLES
    // Define your app-specific variables here (counters, strings, states, etc.)
    // ------------------------------------


public:
    // 2. RENAME the constructor to match your class name.
    // Set your Display Name (appears on icon) and Theme Color (icon background color).
    AppTemplate() : AppBase("TEMPLATE", TFT_PURPLE) {
        // Initialize your variables here if needed
    }

    // ------------------------------------
    // LIFECYCLE METHOD: START
    // This runs EXACTLY ONCE the moment a user taps your app icon.
    // ------------------------------------
    void start() override {
        // 1. Wipe the screen to draw your fresh app canvas
        tft.fillScreen(TFT_BLACK);

        // 2. Draw your static UI elements (Title bar, headers, borders, etc.)
        tft.fillRect(0, 0, 240, 30, TFT_PURPLE);
        tft.setTextColor(TFT_WHITE);
        tft.setTextSize(2);
        tft.drawString("Template App", 10, 5);

        // 3. Draw a basic Exit Button layout (Top Right)
        tft.fillRect(190, 5, 40, 20, TFT_RED);
        tft.setTextSize(1);
        tft.drawString("EXIT", 200, 10);

        // 4. (Optional) Call a helper function to draw the rest of your UI components
    }

    // ------------------------------------
    // LIFECYCLE METHOD: LOOP
    // This runs continuously while your app is active, hijacking the main OS loop.
    // ------------------------------------
    void loop() override {
        // Use this for live updates like ticking clocks, animations, or sensor reading updates.
        // CRITICAL: Keep this non-blocking! Do NOT use long delay() statements here.
    }

    // ------------------------------------
    // LIFECYCLE METHOD: TOUCH
    // This triggers automatically whenever the screen is tapped while your app is open.
    // ------------------------------------
    void touch(uint16_t x, uint16_t y) override {
        // 1. Always check for your Exit Button condition first!
        // This matches the red EXIT box drawn in start()
        if (x > 190 && x < 230 && y > 5 && y < 25) {
            closeCurrentApp(); // Hands control back to the OS Launcher
            return;
        }

        // 2. Add your custom button/touch bounding boxes below
        // Example:
        // if (x > btnX && x < (btnX + btnW) && y > btnY && y < (btnY + btnH)) {
        //     // Do something when button is clicked!
        // }
    }
};

// 3. CRITICAL STEP: RENAME "AppTemplate" to match your exact class name above.
// Leave off quotes and ".h". This handles the dynamic background registration!
REGISTER_APP(AppTemplate);
