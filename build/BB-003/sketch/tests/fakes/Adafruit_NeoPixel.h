#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/Adafruit_NeoPixel.h"
#pragma once
#include <cstdint>
constexpr int NEO_GRB = 0, NEO_KHZ800 = 0;
inline uint32_t fakePixels[4]={};
inline unsigned fakeStripShows=0;
struct Adafruit_NeoPixel {
    Adafruit_NeoPixel(int, int, int) {}
    void begin() {}
    void setBrightness(int) {}
    void clear() {for(auto& pixel:fakePixels)pixel=0;}
    void show() {++fakeStripShows;}
    uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return (r << 16) | (g << 8) | b; }
    void setPixelColor(int i, uint32_t color) {if(i>=0&&i<4)fakePixels[i]=color;}
};
