#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/HT16K33_Lib_For_ESP32.h"
#pragma once
#include <cstdint>
inline uint8_t fakeMatrix[8] = {};
struct ESP32_HT16K33 {
    void init(uint8_t, int, int) {}
    void setBrightness(int) {}
    void showLedMatrix(uint8_t *frame, int, int) {
        for (int row = 0; row < 8; ++row) fakeMatrix[row] = frame[row];
    }
    void show() {}
};
