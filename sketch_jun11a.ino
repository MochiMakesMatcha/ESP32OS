#include <SPI.h>
#include <TFT_eSPI.h>
#include <ChronosESP32.h>
#include <ESP32Time.h>
#include <vector> 
#include <WiFi.h>
#include <Preferences.h>

// 1. MUST INCLUDE THE BASE CLASS FIRST
#include "AppBase.h" 

// --- AUTO-REGISTER SYSTEM ---
inline std::vector<AppBase*>& getInstalledApps() {
  static std::vector<AppBase*> apps;
  return apps;
}

struct AppRegistrar {
  AppRegistrar(AppBase* app) {
    getInstalledApps().push_back(app);
  }
};

#define REGISTER_APP(AppClass) \
  static AppClass app_instance_##AppClass; \
  static AppRegistrar reg_##AppClass(&app_instance_##AppClass)

AppBase* activeApp = nullptr; 

void closeCurrentApp() {
  activeApp = nullptr;
  extern bool pageChanged;
  pageChanged = true;
}

// ==========================================
// 2. INCLUDE SPECIFIC APPS HERE
// ==========================================
#include "App_Flashlight.h"
#include "App_Counter.h"
#include "App_Calculator.h"
#include "App_CatPet.h"
#include "App_DinoGame.h"
#include "App_FlappyBirdGame.h"
#include "App_DonkeyGame.h"


// --- SYSTEM GLOBALS ---
TFT_eSPI tft = TFT_eSPI();
ChronosESP32 chronos("CrowPanel Hub");
ESP32Time rtc; 

// --- WIFI CONFIG GLOBALS ---
String tempSSID = "";
String tempPass = "";
int wifiEditingMode = 0; // 0 = SSID, 1 = Pass
int kbdState = 0;        // 0 = abc, 1 = ABC, 2 = 123

// --- NOTIFICATION QUEUE ---
struct LocalAlert { String app; String title; String message; };
LocalAlert myAlerts[3];
int alertCount = 0;

// --- BLUETOOTH AUDIO GLOBALS ---
int btVolume = 50;        // 0-100
bool btIsPlaying = false; // Play/Pause state
String btDeviceName = "Bluetooth Device";
bool btIsConnected = false;
unsigned long lastVolumeChange = 0; // Debounce volume updates

// Navigation States
int currentPage = 0; // 0 = Clock, 1 = Notifications, 2 = Bluetooth, 3 = Launcher, 4 = WiFi Setup
int localNotifIndex = 0;   
int appLauncherPage = 0; // Tracks which page of apps we are on
const int APPS_PER_PAGE = 4; // Max apps per screen

bool pageChanged = true;   
unsigned long lastTouch = 0;
int lastSecond = -1;

// Clock Math
const int cx = 120, cy = 95, r_sec = 50, r_min = 42, r_hr = 28;
int osx = cx, osy = cy, omx = cx, omy = cy, ohx = cx, ohy = cy;

// Nav Button Coordinates
const int mainBtnX = 170, mainBtnY = 260, mainBtnW = 60, mainBtnH = 50;
const int prevBtnX = 160, prevBtnY = 0, prevBtnW = 40, prevBtnH = 24;
const int nextBtnX = 200, nextBtnY = 0, nextBtnW = 40, nextBtnH = 24;


void setup() {
  Serial.begin(115200);

  // --- 1. HEADLESS WIFI BOOT ---
  Preferences preferences;
  preferences.begin("wifi", false);
  String savedSSID = preferences.getString("ssid", "");
  String savedPass = preferences.getString("pass", "");
  
  // Populate the UI variables for Page 4
  tempSSID = savedSSID;
  tempPass = savedPass;
  preferences.end();

  if (savedSSID.length() > 0) {
    WiFi.begin(savedSSID.c_str(), savedPass.c_str());
    
    // Give it up to 8 seconds to connect blindly
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 8000) {
      delay(100);
    }

    // --- 2. BACKUP TIMEKEEPING (NTP) ---
    // AEST is UTC+10 (36000 seconds)
    if (WiFi.status() == WL_CONNECTED) {
      configTime(36000, 0, "pool.ntp.org");
      struct tm timeinfo;
      if (getLocalTime(&timeinfo, 5000)) {
        rtc.setTimeStruct(timeinfo); 
      }
    }
  }

  // --- 3. WAKE UP THE SCREEN ---
  pinMode(27, OUTPUT);
  digitalWrite(27, HIGH); 

  tft.init();
  tft.setRotation(0); 

  // Hardcoded Calibrations
  uint16_t calData[5] = { 339, 3420, 249, 3392, 2 };
  tft.setTouch(calData);

  chronos.begin();
}

void loop() {
  // If an app is currently open, hijack the loop
  if (activeApp != nullptr) {
    activeApp->loop();
    
    uint16_t tx = 0, ty = 0;
    if (tft.getTouch(&tx, &ty)) {
      if (millis() - lastTouch > 250) { 
        activeApp->touch(tx, ty);
        lastTouch = millis();
      }
    }
    delay(50);
    return;
  }

  // --- STANDARD OS BACKGROUND TASKS ---
  chronos.loop(); 

  // Update Bluetooth state from Chronos
  updateBluetoothState(); 

  int pending = chronos.getNotificationCount();
  if (pending > 0) {
    for (int i = 0; i < pending; i++) {
      Notification n = chronos.getNotificationAt(i);
      myAlerts[2] = myAlerts[1];
      myAlerts[1] = myAlerts[0];
      myAlerts[0].app = n.app;
      myAlerts[0].title = n.title;
      myAlerts[0].message = n.message;
      if (alertCount < 3) alertCount++;
    }
    chronos.clearNotifications(); 
    localNotifIndex = 0; 
    if (currentPage == 1) pageChanged = true;
  }

  uint16_t tx = 0, ty = 0;
  if (tft.getTouch(&tx, &ty)) {
    if (millis() - lastTouch > 300) { 
      handleTouch(tx, ty);
      lastTouch = millis();
    }
  }

  // --- OS RENDER ENGINE ---
  if (currentPage == 0) {
    if (pageChanged) { drawClockPageStatic(); pageChanged = false; lastSecond = -1; }
    updateClockPageDynamic();
  } else if (currentPage == 1) {
    if (pageChanged) { drawSingleNotificationPage(); pageChanged = false; }
  } else if (currentPage == 2) {
    if (pageChanged) { drawBluetoothAudioPage(); pageChanged = false; }
  } else if (currentPage == 3) {
    if (pageChanged) { drawLauncherPage(); pageChanged = false; }
  } else if (currentPage == 4) {
    if (pageChanged) { drawWiFiPage(); pageChanged = false; }
  }
  delay(50);
}

void handleTouch(uint16_t tx, uint16_t ty) {
  // 1. Check Main Toggle Button (RESTORED for all pages)
  if (tx >= mainBtnX && tx <= (mainBtnX + mainBtnW) && ty >= mainBtnY && ty <= (mainBtnY + mainBtnH)) {
    currentPage++;
    if (currentPage > 4) currentPage = 0; // Cycle back to Clock
    
    // Skip empty notification page if no alerts exist
    if (currentPage == 1 && alertCount == 0) currentPage = 2; 
    
    pageChanged = true;
    return;
  }

  // 2. Notification Nav Arrows
  if (currentPage == 1 && ty <= 35) {
    if (tx >= prevBtnX && tx < prevBtnX + prevBtnW && localNotifIndex > 0) {
      localNotifIndex--; pageChanged = true;
    }
    else if (tx >= nextBtnX && tx <= nextBtnX + nextBtnW && localNotifIndex < alertCount - 1) {
      localNotifIndex++; pageChanged = true;
    }
  }

  // 3. Bluetooth Audio Controls
  if (currentPage == 2) {
    // Volume Up Button (lower left)
    if (tx >= 10 && tx <= 80 && ty >= 175 && ty <= 230) {
      if (btVolume < 100) {
        btVolume += 5;
        if (chronos.isConnected()) {
          chronos.setVolume(btVolume);
          Serial.println("[BT] Volume: " + String(btVolume) + "%");
        }
        lastVolumeChange = millis();
      }
      pageChanged = true;
      return;
    }
    // Volume Down Button (lower right)
    if (tx >= 160 && tx <= 230 && ty >= 175 && ty <= 230) {
      if (btVolume > 0) {
        btVolume -= 5;
        if (chronos.isConnected()) {
          chronos.setVolume(btVolume);
          Serial.println("[BT] Volume: " + String(btVolume) + "%");
        }
        lastVolumeChange = millis();
      }
      pageChanged = true;
      return;
    }
    // Previous Track Button (upper left)
    if (tx >= 10 && tx <= 70 && ty >= 62 && ty <= 127) {
      if (chronos.isConnected()) {
        chronos.musicControl(MUSIC_PREVIOUS);
        Serial.println("[BT] Previous track");
      }
      pageChanged = true;
      return;
    }
    // Play/Pause Button (upper center)
    if (tx >= 80 && tx <= 160 && ty >= 62 && ty <= 127) {
      if (chronos.isConnected()) {
        chronos.musicControl(MUSIC_TOGGLE);
        Serial.println("[BT] Play/Pause toggled");
        btIsPlaying = !btIsPlaying;
      }
      pageChanged = true;
      return;
    }
    // Next Track Button (upper right)
    if (tx >= 170 && tx <= 230 && ty >= 62 && ty <= 127) {
      if (chronos.isConnected()) {
        chronos.musicControl(MUSIC_NEXT);
        Serial.println("[BT] Next track");
      }
      pageChanged = true;
      return;
    }
  }

  // 4. App Launcher Touch Detection (Arrows & Grid)
  if (currentPage == 3) {
    int totalApps = getInstalledApps().size();
    int maxPages = (totalApps == 0) ? 1 : (totalApps + APPS_PER_PAGE - 1) / APPS_PER_PAGE;

    // Check Top Nav Arrows
    if (ty <= 35) {
      if (tx >= prevBtnX && tx < prevBtnX + prevBtnW && appLauncherPage > 0) {
        appLauncherPage--; pageChanged = true; return;
      }
      else if (tx >= nextBtnX && tx <= nextBtnX + nextBtnW && appLauncherPage < maxPages - 1) {
        appLauncherPage++; pageChanged = true; return;
      }
    }

    // Check App Grid Tap
    for (int i = 0; i < APPS_PER_PAGE; i++) {
      int appIndex = (appLauncherPage * APPS_PER_PAGE) + i;
      if (appIndex >= totalApps) break; // Don't check beyond installed apps

      int col = i % 2;
      int row = i / 2;
      int bx = 20 + (col * 110);
      int by = 50 + (row * 100);
      
      if (tx >= bx && tx <= bx + 90 && ty >= by && ty <= by + 80) {
        activeApp = getInstalledApps()[appIndex];
        activeApp->start(); 
        return;
      }
    }
  }

  // 5. WiFi QWERTY Touch Detection
  if (currentPage == 4) {
    // Input Field Toggles
    if (ty >= 35 && ty <= 65) { wifiEditingMode = 0; pageChanged = true; return; }
    if (ty >= 70 && ty <= 100) { wifiEditingMode = 1; pageChanged = true; return; }

    // Keyboard Row Data
    String r1, r2, r3;
    if (kbdState == 0) { r1 = "qwertyuiop"; r2 = "asdfghjkl-"; r3 = "zxcvbnm._@"; }
    else if (kbdState == 1) { r1 = "QWERTYUIOP"; r2 = "ASDFGHJKL-"; r3 = "ZXCVBNM._@"; }
    else { r1 = "1234567890"; r2 = "!#$%&()*+/"; r3 = ":;<=>?[]^~"; }

    int keyIdx = tx / 24; // Each key is exactly 24px wide (240 / 10 = 24)

    if (ty >= 110 && ty < 145) {
      if (keyIdx >= 0 && keyIdx < 10) {
        if (wifiEditingMode == 0) tempSSID += r1[keyIdx]; else tempPass += r1[keyIdx];
        pageChanged = true; return;
      }
    }
    else if (ty >= 148 && ty < 183) {
      if (keyIdx >= 0 && keyIdx < 10) {
        if (wifiEditingMode == 0) tempSSID += r2[keyIdx]; else tempPass += r2[keyIdx];
        pageChanged = true; return;
      }
    }
    else if (ty >= 186 && ty < 221) {
      if (keyIdx >= 0 && keyIdx < 10) {
        if (wifiEditingMode == 0) tempSSID += r3[keyIdx]; else tempPass += r3[keyIdx];
        pageChanged = true; return;
      }
    }
    else if (ty >= 224 && ty < 259) {
      // Row 4: Toggle (0-60), Space (60-180), Del (180-240)
      if (tx < 60) {
        kbdState = (kbdState + 1) % 3;
        pageChanged = true; return;
      } else if (tx >= 60 && tx < 180) {
        if (wifiEditingMode == 0) tempSSID += ' '; else tempPass += ' ';
        pageChanged = true; return;
      } else if (tx >= 180) {
        if (wifiEditingMode == 0 && tempSSID.length() > 0) tempSSID.remove(tempSSID.length()-1);
        else if (wifiEditingMode == 1 && tempPass.length() > 0) tempPass.remove(tempPass.length()-1);
        pageChanged = true; return;
      }
    }
    else if (ty >= 265 && ty <= 310 && tx >= 10 && tx <= 150) {
      // SAVE AND RESTART Button 
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE);
      tft.setTextSize(2);
      tft.drawString("Saving...", 70, 140);
      
      Preferences prefs;
      prefs.begin("wifi", false);
      prefs.putString("ssid", tempSSID);
      prefs.putString("pass", tempPass);
      prefs.end();

      delay(500); 
      tft.drawString("Restarting nya~", 30, 170);
      delay(1000);
      ESP.restart(); 
    }
  }
}

// ==========================================
// OS UI DRAWING FUNCTIONS
// ==========================================

void updateBluetoothState() {
  // Sync connection status from Chronos
  bool wasConnected = btIsConnected;
  btIsConnected = chronos.isConnected();
  
  if (btIsConnected != wasConnected) {
    Serial.println(btIsConnected ? "[BT] Device connected" : "[BT] Device disconnected");
  }
  
  // Device name and state are tracked locally since Chronos doesn't expose getters
  // btDeviceName, btVolume, and btIsPlaying update when buttons are pressed
}

void drawMainChevron() {
  tft.drawRoundRect(mainBtnX, mainBtnY, mainBtnW, mainBtnH, 4, TFT_BLUE);
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(2);
  
  if (currentPage == 0) tft.drawString("LOG", mainBtnX + 13, mainBtnY + 18); 
  else if (currentPage == 1) tft.drawString("BT", mainBtnX + 16, mainBtnY + 18);
  else if (currentPage == 2) tft.drawString("APP", mainBtnX + 13, mainBtnY + 18);
  else if (currentPage == 3) tft.drawString("WIFI", mainBtnX + 8, mainBtnY + 18);
  else tft.drawString("CLK", mainBtnX + 13, mainBtnY + 18);
}

void drawClockPageStatic() {
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, 240, 24, tft.color565(30, 30, 30));
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.drawString("DASHBOARD STATUS", 10, 8);

  drawMainChevron();

  tft.drawCircle(cx, cy, 58, TFT_BLUE);
  tft.fillRect(cx - 2, cy - 57, 4, 6, TFT_WHITE); 
  tft.fillRect(cx - 2, cy + 51, 4, 6, TFT_WHITE); 
  tft.fillRect(cx - 57, cy - 2, 6, 4, TFT_WHITE); 
  tft.fillRect(cx + 51, cy - 2, 6, 4, TFT_WHITE); 
}

void updateClockPageDynamic() {
  int currentSecond = rtc.getSecond();
  if (currentSecond == lastSecond) return; 
  lastSecond = currentSecond;

  tft.drawLine(cx, cy, osx, osy, TFT_BLACK);
  tft.drawLine(cx, cy, omx, omy, TFT_BLACK);
  tft.drawLine(cx, cy, ohx, ohy, TFT_BLACK);

  float s_rad = currentSecond * 6.0 * 0.0174532925;
  float m_rad = rtc.getMinute() * 6.0 * 0.0174532925;
  float h_rad = ((rtc.getHour(true) % 12) * 30.0 + rtc.getMinute() * 0.5) * 0.0174532925;

  osx = cx + r_sec * sin(s_rad);
  osy = cy - r_sec * cos(s_rad);
  omx = cx + r_min * sin(m_rad);
  omy = cy - r_min * cos(m_rad);
  ohx = cx + r_hr  * sin(h_rad);
  ohy = cy - r_hr  * cos(h_rad);

  tft.drawLine(cx, cy, omx, omy, TFT_WHITE);      
  tft.drawLine(cx, cy, ohx, ohy, TFT_DARKCYAN);   
  tft.drawLine(cx, cy, osx, osy, TFT_RED);        
  tft.fillCircle(cx, cy, 3, TFT_RED);             

  tft.fillRect(0, 160, 160, 95, TFT_BLACK); 
  
  tft.setTextSize(2);
  if (chronos.isConnected()) {
    tft.setTextColor(TFT_GREEN);
    tft.drawString("SYNCED", 20, 165);
    tft.setTextColor(TFT_LIGHTGREY);
    tft.setTextSize(1);
    tft.drawString("BAT: " + String(chronos.getPhoneBattery()) + "%", 110, 170);
  } else {
    tft.setTextColor(TFT_RED);
    tft.drawString("OFFLINE", 20, 165);
  }

  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(4);
  tft.drawString(rtc.getTime("%H:%M"), 20, 190);

  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(2);
  tft.drawString(rtc.getAmPm(false), 145, 205); 
  tft.setTextColor(TFT_WHITE);
  tft.drawString(rtc.getDate(false), 20, 235); 
}

void drawSingleNotificationPage() {
  tft.fillScreen(TFT_BLACK);
  if (alertCount == 0) { currentPage = 2; pageChanged = true; return; }
  if (localNotifIndex >= alertCount) localNotifIndex = alertCount - 1;

  drawMainChevron();

  tft.fillRect(0, 0, 240, 24, TFT_BLUE);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  String statusHeader = "LOG (" + String(localNotifIndex + 1) + "/" + String(alertCount) + ")";
  tft.drawString(statusHeader, 10, 8);

  tft.setTextColor(localNotifIndex > 0 ? TFT_WHITE : TFT_DARKGREY); 
  tft.drawString("<", prevBtnX + 15, 8);
  tft.setTextColor(localNotifIndex < alertCount - 1 ? TFT_WHITE : TFT_DARKGREY); 
  tft.drawString(">", nextBtnX + 15, 8);

  LocalAlert n = myAlerts[localNotifIndex];
  tft.fillRect(0, 32, 240, 22, tft.color565(45, 45, 45));
  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(1);
  tft.drawString(n.app.length() > 0 ? n.app : "System", 10, 39);

  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(2);
  String cleanTitle = n.title;
  if (cleanTitle.length() > 16) cleanTitle = cleanTitle.substring(0, 14) + "...";
  tft.drawString(cleanTitle, 10, 65);

  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  String msg = n.message;
  int yOffset = 95;
  for (unsigned int i = 0; i < msg.length(); i += 17) {
    if (yOffset > 245) break; 
    tft.drawString(msg.substring(i, i + 17), 10, yOffset);
    yOffset += 20; 
  }
}

void drawBluetoothAudioPage() {
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, 240, 24, tft.color565(30, 30, 30));
  
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.drawString("BLUETOOTH AUDIO", 10, 8);

  drawMainChevron();

  // Connection Status & Device Info (compact top section)
  tft.setTextColor(btIsConnected ? TFT_GREEN : TFT_RED);
  tft.fillCircle(235, 40, 4, btIsConnected ? TFT_GREEN : TFT_RED);
  
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(1);
  String displayName = btDeviceName;
  if (displayName.length() > 24) {
    displayName = displayName.substring(0, 21) + "...";
  }
  tft.drawString(displayName, 10, 35);
  
  tft.setTextColor(btIsConnected ? TFT_GREEN : TFT_RED);
  tft.setTextSize(1);
  tft.drawString(btIsConnected ? "CONNECTED" : "OFFLINE", 10, 48);

  // ========== PLAYBACK CONTROLS AT TOP ==========
  
  // Previous Track Button (left)
  tft.fillRoundRect(10, 62, 60, 65, 6, TFT_DARKCYAN);
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(2);
  tft.drawString("|<", 23, 88);

  // Play/Pause Button (center) - LARGER
  tft.fillRoundRect(80, 62, 80, 65, 6, btIsPlaying ? TFT_ORANGE : TFT_LIGHTGREY);
  tft.setTextColor(TFT_BLACK);
  tft.setTextSize(4);
  tft.drawString(btIsPlaying ? "||" : ">", 105, 80);

  // Next Track Button (right)
  tft.fillRoundRect(170, 62, 60, 65, 6, TFT_DARKCYAN);
  tft.setTextColor(TFT_CYAN);
  tft.setTextSize(2);
  tft.drawString(">|", 182, 88);

  // ========== VOLUME CONTROLS LOWER DOWN ==========
  
  // Volume Label & Percentage
  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(1);
  tft.drawString("VOL: " + String(btVolume) + "%", 10, 143);
  
  // Volume bar visualization (wider)
  int barWidth = (btVolume / 100.0) * 160;
  tft.fillRect(10, 154, 160, 14, tft.color565(40, 40, 40));
  tft.fillRect(10, 154, barWidth, 14, TFT_GREEN);
  tft.drawRect(10, 154, 160, 14, TFT_CYAN);

  // Volume Up Button (left side)
  tft.fillRoundRect(10, 175, 70, 55, 6, TFT_GREEN);
  tft.setTextColor(TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("+", 38, 196);

  // Volume Down Button (right side)
  tft.fillRoundRect(160, 175, 70, 55, 6, TFT_RED);
  tft.setTextColor(TFT_BLACK);
  tft.setTextSize(3);
  tft.drawString("-", 193, 196);

  // Status text at bottom
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  String statusText = btIsPlaying ? "Playing" : "Paused";
  if (!btIsConnected) {
    statusText = "No Device";
  }
  tft.drawString(statusText, 10, 250);
}

void drawLauncherPage() {
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, 240, 24, tft.color565(30, 30, 30));
  
  int totalApps = getInstalledApps().size();
  int maxPages = (totalApps == 0) ? 1 : (totalApps + APPS_PER_PAGE - 1) / APPS_PER_PAGE;
  
  // Header with Pagination Status
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  String header = "APPS (" + String(appLauncherPage + 1) + "/" + String(maxPages) + ")";
  tft.drawString(header, 10, 8);

  // Nav Arrows
  tft.setTextColor(appLauncherPage > 0 ? TFT_WHITE : TFT_DARKGREY); 
  tft.drawString("<", prevBtnX + 15, 8);
  tft.setTextColor(appLauncherPage < maxPages - 1 ? TFT_WHITE : TFT_DARKGREY); 
  tft.drawString(">", nextBtnX + 15, 8);

  drawMainChevron();

  // Draw App Grid for Current Page
  for (int i = 0; i < APPS_PER_PAGE; i++) {
    int appIndex = (appLauncherPage * APPS_PER_PAGE) + i;
    if (appIndex >= totalApps) break; // Reached end of installed apps

    int col = i % 2;
    int row = i / 2;
    int x = 20 + (col * 110);
    int y = 50 + (row * 100);
    
    tft.fillRoundRect(x, y, 90, 80, 8, getInstalledApps()[appIndex]->color);
    
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(1);
    tft.drawString(getInstalledApps()[appIndex]->name, x + 10, y + 35);
  }
}

void drawWiFiPage() {
  tft.fillScreen(TFT_BLACK);
  
  // Top Bar 
  tft.fillRect(0, 0, 240, 30, tft.color565(30, 30, 30));
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(1);
  tft.drawString("WIFI SETUP", 10, 10);

  drawMainChevron();

  // Input Fields 
  tft.drawRect(5, 35, 230, 30, wifiEditingMode == 0 ? TFT_CYAN : TFT_DARKGREY);
  tft.setTextColor(wifiEditingMode == 0 ? TFT_CYAN : TFT_WHITE);
  tft.drawString("SSID: " + tempSSID, 10, 43);

  tft.drawRect(5, 70, 230, 30, wifiEditingMode == 1 ? TFT_CYAN : TFT_DARKGREY);
  tft.setTextColor(wifiEditingMode == 1 ? TFT_CYAN : TFT_WHITE);
  tft.drawString("PWD: " + tempPass, 10, 78);

  // Keyboard Rows Data
  String r1, r2, r3;
  if (kbdState == 0) { r1 = "qwertyuiop"; r2 = "asdfghjkl-"; r3 = "zxcvbnm._@"; }
  else if (kbdState == 1) { r1 = "QWERTYUIOP"; r2 = "ASDFGHJKL-"; r3 = "ZXCVBNM._@"; }
  else { r1 = "1234567890"; r2 = "!#$%&()*+/"; r3 = ":;<=>?[]^~"; }

  // Draw Grid Keys 
  tft.setTextSize(2);
  for (int i = 0; i < 10; i++) {
    // Row 1
    tft.drawRect(i * 24, 110, 24, 35, TFT_DARKGREY);
    tft.drawChar(r1[i], i * 24 + 6, 120);
    // Row 2
    tft.drawRect(i * 24, 148, 24, 35, TFT_DARKGREY);
    tft.drawChar(r2[i], i * 24 + 6, 158);
    // Row 3
    tft.drawRect(i * 24, 186, 24, 35, TFT_DARKGREY);
    tft.drawChar(r3[i], i * 24 + 6, 196);
  }

  // Row 4: Controls
  tft.setTextSize(1);
  
  // State Toggle
  tft.drawRect(0, 224, 60, 35, TFT_YELLOW);
  tft.setTextColor(TFT_YELLOW);
  tft.drawString(kbdState == 0 ? "ABC" : (kbdState == 1 ? "123" : "abc"), 20, 237);
  
  // Spacebar
  tft.drawRect(60, 224, 120, 35, TFT_WHITE);
  tft.setTextColor(TFT_WHITE);
  tft.drawString("SPACE", 105, 237);
  
  // Delete
  tft.drawRect(180, 224, 60, 35, TFT_RED);
  tft.setTextColor(TFT_RED);
  tft.drawString("DEL", 200, 237);

  // SAVE AND REBOOT Button 
  tft.fillRoundRect(10, 265, 145, 45, 8, TFT_GREEN);
  tft.setTextColor(TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("SAVE/BOOT", 23, 280);
}
