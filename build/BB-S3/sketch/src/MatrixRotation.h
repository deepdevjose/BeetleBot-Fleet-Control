#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/MatrixRotation.h"
#pragma once

#include <stdint.h>

namespace MatrixRotation {
    inline void counterClockwise(const uint8_t input[8], uint8_t output[8]) {
        for (uint8_t row = 0; row < 8; ++row) {
            output[row] = 0;
        }

        for (uint8_t row = 0; row < 8; ++row) {
            for (uint8_t column = 0; column < 8; ++column) {
                if (input[row] & (0x80u >> column)) {
                    output[7 - column] |= 0x80u >> row;
                }
            }
        }
    }
}
