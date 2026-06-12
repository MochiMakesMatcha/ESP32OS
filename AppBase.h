#ifndef AppBase_h
#define AppBase_h

#include <TFT_eSPI.h>

extern TFT_eSPI tft;
extern void closeCurrentApp();

class AppBase {
public:
    const char* name;
    uint16_t color;

    AppBase(const char* appName, uint16_t appColor) : name(appName), color(appColor) {}
    virtual ~AppBase() {}

    virtual void start() = 0;
    virtual void loop() = 0;
    virtual void touch(uint16_t x, uint16_t y) = 0;
};

#endif
