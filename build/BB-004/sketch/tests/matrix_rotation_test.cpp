#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/matrix_rotation_test.cpp"
#include <cassert>
#include <cstdint>

#include "../src/MatrixRotation.h"

static void assertFrameEquals(const uint8_t actual[8], const uint8_t expected[8]) {
    for (int row = 0; row < 8; ++row) {
        assert(actual[row] == expected[row]);
    }
}

int main() {
    const uint8_t corners[8] = {
        0x80, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const uint8_t expectedCorners[8] = {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x80
    };
    const uint8_t letterT[8] = {
        0xFF, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18
    };
    const uint8_t expectedT[8] = {
        0x80, 0x80, 0x80, 0xFF, 0xFF, 0x80, 0x80, 0x80
    };
    uint8_t rotated[8];

    MatrixRotation::counterClockwise(corners, rotated);
    assertFrameEquals(rotated, expectedCorners);
    MatrixRotation::counterClockwise(letterT, rotated);
    assertFrameEquals(rotated, expectedT);

    uint8_t second[8];
    for (int turn = 0; turn < 3; ++turn) {
        MatrixRotation::counterClockwise(rotated, second);
        for (int row = 0; row < 8; ++row) {
            rotated[row] = second[row];
        }
    }
    assertFrameEquals(rotated, letterT);
}
