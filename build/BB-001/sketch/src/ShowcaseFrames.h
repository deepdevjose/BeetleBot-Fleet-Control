#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/ShowcaseFrames.h"
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "../RobotConfig.h"
#include "MatrixFrames.h"
#include "MatrixRotation.h"
#include "RadarScan.h"

namespace ShowcaseFrames {
    inline void clear(uint8_t out[8]) {
        for (uint8_t i = 0; i < 8; ++i) out[i] = 0;
    }

    inline void pixel(uint8_t out[8], int x, int y) {
        if (x >= 0 && x < 8 && y >= 0 && y < 8) out[y] |= 0x80u >> x;
    }

    inline void symbol(Symbol value, uint8_t out[8], bool smallHeart = false) {
        static const uint8_t SMALL_HEART[8] = {0x00,0x00,0x24,0x7E,0x7E,0x3C,0x18,0x00};
        const uint8_t *source = MatrixFrames::I_FULL;
        switch (value) {
            case Symbol::I: source = MatrixFrames::I_FULL; break;
            case Symbol::O: source = MatrixFrames::O_FULL; break;
            case Symbol::T: source = MatrixFrames::T_FULL; break;
            case Symbol::HEART:
                source = smallHeart ? SMALL_HEART : MatrixFrames::HEART_FULL;
                break;
        }
        for (uint8_t i = 0; i < 8; ++i) out[i] = source[i];
        if (value == Symbol::HEART && !smallHeart) {
            // The full heart is stored in mounting coordinates. Undo the
            // show's output rotation so the original outline stays upright.
            uint8_t temp[8];
            for (uint8_t turn = 0; turn < 3; ++turn) {
                MatrixRotation::counterClockwise(out, temp);
                for (uint8_t i = 0; i < 8; ++i) out[i] = temp[i];
            }
        }
    }

    inline void shift(const uint8_t source[8], int dx, int dy, uint8_t out[8]) {
        clear(out);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                if (source[y] & (0x80u >> x)) pixel(out, x + dx, y + dy);
    }

    // 5x7 uppercase alphabet, encoded as columns (top pixel in bit 0).
    inline uint8_t glyphColumn(char c, uint8_t column) {
        static const uint8_t alphabet[26][5] = {
            {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36},
            {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
            {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
            {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F},
            {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01},
            {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
            {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F},
            {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
            {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
            {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01},
            {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
            {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
            {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}
        };
        static const uint8_t ampersand[5] = {0x36,0x49,0x55,0x22,0x50};
        if (column >= 5) return 0;
        if (c >= 'A' && c <= 'Z') return alphabet[c - 'A'][column];
        return c == '&' ? ampersand[column] : 0;
    }

    inline void scrollText(const char *text, size_t length, uint32_t tick,
                           uint8_t out[8]) {
        clear(out);
        for (int x = 0; x < 8; ++x) {
            const int32_t position = static_cast<int32_t>(tick) + x - 8;
            if (position < 0 || static_cast<size_t>(position) >= length * 6) continue;
            const uint8_t col = glyphColumn(text[position / 6], position % 6);
            for (int y = 0; y < 7; ++y)
                if (col & (1u << y)) pixel(out, x, y);
        }
    }

    inline void copy(const uint8_t source[8], uint8_t out[8]) {
        for (uint8_t i = 0; i < 8; ++i) out[i] = source[i];
    }

    inline void fleetWave(Symbol identity, uint32_t tick, bool group, uint8_t out[8]) {
        const uint32_t start = ShowcaseTuning::waveOffset(group);
        if (tick < start) {
            pixel(out, 3, 7);
            pixel(out, 4, 7);
            return;
        }
        uint8_t base[8];
        symbol(group ? ROBOT_ROLE : identity, base, tick - start < 2);
        shift(base, 0, tick - start < 2 ? 1 : 0, out);
    }

    inline void factoryIntro(uint32_t tick, uint8_t out[8]) {
        if (tick >= 27) {
            static const uint8_t check[8] = {0x00,0x00,0x02,0x04,0x88,0x50,0x20,0x00};
            copy(check, out);
            if (tick % 4 < 2) {
                pixel(out, 1, 1);
                pixel(out, 6, 6);
            }
            return;
        }

        // Press above a conveyor. The part pauses under the press, then exits.
        const bool stamping = tick >= 10 && tick < 17;
        const int partX = tick < 10 ? -2 + static_cast<int>((tick + 1) / 2) :
                          tick < 17 ? 3 : 3 + static_cast<int>((tick - 17) / 2);
        out[0] = 0x7E;
        out[1] = 0x18;
        out[2] = stamping ? 0x18 : 0x3C;
        if (stamping) out[3] = 0x3C;
        pixel(out, partX, 4);
        pixel(out, partX + 1, 4);
        pixel(out, partX, 5);
        pixel(out, partX + 1, 5);
        out[6] = 0xFF;
        out[7] = tick % 2 ? 0xAA : 0x55;
        if (stamping && tick % 2) {
            pixel(out, 0, 3);
            pixel(out, 6, 4);
        }
    }

    inline void render(uint8_t scene, Symbol identity, uint32_t tick,
                       uint8_t out[8], bool group = false, int radarAngle = 0) {
        using namespace ShowcaseTuning;
        clear(out);
        uint8_t base[8];
        switch (scene) {
            case 1: { // Build the current identity, then give it a heartbeat.
                symbol(identity, base, (tick % 12) < 3);
                const uint8_t rows = tick < 8 ? tick + 1 : 8;
                for (uint8_t y = 0; y < rows; ++y) out[y] = base[y];
                if (tick >= 8 && tick % 8 < 2) {
                    pixel(out, 0, 0); pixel(out, 7, 7);
                }
                break;
            }
            case 2: { // Orbit a moving point around the identity.
                symbol(identity, base);
                // Leave the perimeter free so the orbit remains visible on O.
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 8; ++x)
                        if (base[y] & (0x80u >> x))
                            pixel(out, 1 + x * 6 / 8, 1 + y * 6 / 8);
                const uint8_t phase = tick % 28;
                if (phase < 8) pixel(out, phase, 0);
                else if (phase < 15) pixel(out, 7, phase - 7);
                else if (phase < 22) pixel(out, 21 - phase, 7);
                else pixel(out, 0, 28 - phase);
                break;
            }
            case 3: { // Equalizer alternates with bouncing I/O/T/heart.
                if ((tick / 16) % 2 == 0) {
                    for (int x = 0; x < 8; ++x) {
                        const int height = 1 + (tick * (x % 3 + 1) + x * 3) % 8;
                        for (int y = 8 - height; y < 8; ++y) pixel(out, x, y);
                    }
                } else {
                    symbol(static_cast<Symbol>((tick / 8) % 4), base);
                    shift(base, 0, (tick % 4 == 0) ? -1 : 0, out);
                }
                break;
            }
            case 4: { // Enter from right, hold upright, exit left.
                if (tick >= SIGNATURE_SCROLL_TICKS) {
                    fleetWave(identity, tick - SIGNATURE_SCROLL_TICKS, group, out);
                    break;
                }
                const uint8_t phase = tick % SYMBOL_TICKS;
                symbol(static_cast<Symbol>(tick / SYMBOL_TICKS), base,
                       phase == 8 || phase == 9 || phase == 14 || phase == 15);
                const int dx = phase < 8 ? 8 - phase : (phase < 18 ? 0 : 17 - phase);
                shift(base, dx, 0, out);
                break;
            }
            case 5: { // Scan, animated lock, then a robot face.
                if (tick < RADAR_SCAN_TICKS) {
                    // Forward fan follows the calibrated head limits.
                    const int endX = radarAngle < 0 ? 3 + radarAngle * 3 / RadarServoTuning::LIMIT_DEGREES :
                                                      3 + radarAngle * 4 / RadarServoTuning::LIMIT_DEGREES;
                    out[2] = 0x18;
                    out[3] = 0x42;
                    out[4] = 0x81;
                    for (int i = 0; i <= 4; ++i)
                        pixel(out, 3 + (endX - 3) * i / 4, 7 - i);
                    if (tick % 6 < 3) pixel(out, endX, 2);
                } else if (tick < RADAR_SCAN_TICKS + RADAR_LOCK_TICKS) {
                    const bool flash = tick % 4 < 2;
                    const uint8_t lock[8] = {0x00,0x66,0x42,0x18,0x18,0x42,0x66,0x00};
                    copy(lock, out);
                    if (!flash) out[3] = out[4] = 0x00;
                } else {
                    const bool wink = tick % 19 >= 17;
                    const bool leftEye = (tick / 19) % 2 == 0;
                    out[2] = wink ? (leftEye ? 0x64 : 0x26) : 0x24;
                    out[3] = wink ? (leftEye ? 0x04 : 0x20) : 0x24;
                    out[4] = 0x18;
                    out[5] = 0x42;
                    out[6] = tick % 8 < 4 ? 0x3C : 0x7E;
                }
                break;
            }
            case 6:
                if (tick < LAB_INTRO_TICKS) factoryIntro(tick, out);
                else if (tick < LAB_FINALE_TICK)
                    scrollText(LAB_MESSAGE, sizeof(LAB_MESSAGE) - 1, tick - LAB_INTRO_TICKS, out);
                else fleetWave(identity, tick - LAB_FINALE_TICK, group, out);
                break;
        }
    }
}
