#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/showcase_frames_test.cpp"
#include <cassert>
#include <cstring>
#include <initializer_list>
#include "../RobotConfig.h"
#include "../src/ShowcaseFrames.h"

int main() {
    uint8_t frame[8], expected[8], shifted[8];
    for (uint8_t s = 0; s < 4; ++s) {
        const Symbol value = static_cast<Symbol>(s);
        ShowcaseFrames::symbol(value, frame);
        MatrixRotation::counterClockwise(frame, expected);
        if (value == Symbol::HEART)
            assert(std::memcmp(expected, MatrixFrames::HEART_FULL, 8) == 0);
        for (int dx : {-8, 8}) {
            ShowcaseFrames::shift(frame, dx, 0, shifted);
            assert(std::memcmp(shifted, MatrixFrames::BLANK, 8) == 0);
        }
        // The center of each scrolling segment is exactly the original symbol.
        ShowcaseFrames::render(4, Symbol::I, s * 26 + 10, expected);
        assert(std::memcmp(frame, expected, 8) == 0);
    }

    const char *message = ShowcaseTuning::LAB_MESSAGE;
    const size_t length = sizeof(ShowcaseTuning::LAB_MESSAGE) - 1;
    for (size_t i = 0; i < length; ++i) {
        if (message[i] == ' ') continue;
        bool lit = false;
        for (uint8_t col = 0; col < 5; ++col) lit |= ShowcaseFrames::glyphColumn(message[i], col) != 0;
        assert(lit); // No missing characters in the actual laboratory name.
    }
    ShowcaseFrames::scrollText(message, length, 0, frame);
    assert(std::memcmp(frame, MatrixFrames::BLANK, 8) == 0);
    ShowcaseFrames::scrollText(message, length, 8 + 6 * length, frame);
    assert(std::memcmp(frame, MatrixFrames::BLANK, 8) == 0);

    using namespace ShowcaseTuning;
    // The two heartbeat accents use the same upright small heart.
    ShowcaseFrames::render(4, Symbol::I, 3 * SYMBOL_TICKS + 8, frame);
    ShowcaseFrames::render(4, Symbol::I, 3 * SYMBOL_TICKS + 14, expected);
    assert(std::memcmp(frame, expected, 8) == 0);
    assert(frame[2] == 0x24 && frame[4] == 0x7E && frame[6] == 0x18);

    // Factory intro, intact title, and identity finale each occupy their own phase.
    ShowcaseFrames::render(6, Symbol::I, LAB_INTRO_TICKS - 1, frame);
    assert(std::memcmp(frame, MatrixFrames::BLANK, 8) != 0);
    ShowcaseFrames::render(6, Symbol::I, LAB_INTRO_TICKS + 19, frame);
    ShowcaseFrames::scrollText(message, length, 19, expected);
    assert(std::memcmp(frame, expected, 8) == 0);
    ShowcaseFrames::render(6, Symbol::O, LAB_FINALE_TICK + 2, frame);
    ShowcaseFrames::symbol(Symbol::O, expected);
    assert(std::memcmp(frame, expected, 8) == 0);

    ShowcaseFrames::render(5, Symbol::I, 12, frame, false, -30);
    ShowcaseFrames::render(5, Symbol::I, 12, expected, false, 30);
    assert(std::memcmp(frame, expected, 8) != 0);

    // Clip/bit-shift boundaries and long-running tick arithmetic.
    for (uint8_t scene = 1; scene <= 6; ++scene)
        for (uint32_t tick = 0; tick < 1000; ++tick)
            ShowcaseFrames::render(scene, Symbol::HEART, tick, frame);
}
