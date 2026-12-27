#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/MatrixController.h"
#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <HT16K33_Lib_For_ESP32.h>
// Keyestudio's header defines these as macros; do not let them replace the
// standard fixed-width types throughout the rest of the firmware.
#ifdef uint8_t
#undef uint8_t
#endif
#ifdef uint16_t
#undef uint16_t
#endif
#include "../RobotConfig.h"
#include "MatrixRotation.h"


class MatrixController {
public:
    bool begin(Symbol initialSymbol) {
        matrix_.init(
            RobotPins::MATRIX_ADDRESS,
            RobotPins::MATRIX_SDA,
            RobotPins::MATRIX_SCL
        );

        matrix_.setBrightness(8);
        ready_ = true;

        setSymbol(initialSymbol, false, millis());
        Serial.println("[MATRIX] HT16K33 initialized at I2C 0x70.");
        return true;
    }

    Symbol loadSymbolOrDefault(Symbol defaultSymbol) {
        Preferences preferences;

        if (!preferences.begin("bb-fleet", true)) {
            Serial.println("[NVS] Could not open preferences; using default symbol.");
            return defaultSymbol;
        }

        const uint8_t stored =
            preferences.getUChar("symbol", static_cast<uint8_t>(defaultSymbol));

        preferences.end();

        if (stored > static_cast<uint8_t>(Symbol::HEART)) {
            return defaultSymbol;
        }

        Serial.printf("[NVS] Restored symbol ID %u.\n",
                      static_cast<unsigned int>(stored));
        return static_cast<Symbol>(stored);
    }

    void setSymbol(Symbol symbol, bool persist, uint32_t now) {
        showcaseActive_ = false;
        symbol_ = symbol;
        animationFrame_ = 0;
        animationActive_ = true;
        nextAnimationMs_ = now;
        pulseState_ = false;

        if (persist) {
            Preferences preferences;
            if (preferences.begin("bb-fleet", false)) {
                preferences.putUChar(
                    "symbol",
                    static_cast<uint8_t>(symbol)
                );
                preferences.end();
                Serial.println("[NVS] Symbol saved.");
            } else {
                Serial.println("[NVS] WARNING: symbol could not be saved.");
            }
        }
    }

    void update(uint32_t now) {
        if (!ready_ || showcaseActive_) {
            return;
        }

        if (animationActive_) {
            if (static_cast<int32_t>(now - nextAnimationMs_) < 0) {
                return;
            }

            drawRevealFrame(animationFrame_);
            ++animationFrame_;
            nextAnimationMs_ = now + 105;

            if (animationFrame_ >= revealFrameCount()) {
                animationActive_ = false;
                animationFrame_ = 0;
                nextAnimationMs_ = now + 500;
                drawFinalFrame();
            }
            return;
        }

        if (static_cast<int32_t>(now - nextAnimationMs_) >= 0) {
            if (symbol_ == Symbol::HEART) {
                pulseState_ = !pulseState_;
                draw(pulseState_
                     ? MatrixFrames::HEART_FULL
                     : MatrixFrames::HEART_SMALL);
            } else {
                brightnessHigh_ = !brightnessHigh_;
                matrix_.setBrightness(brightnessOverride_>=0?brightnessOverride_:(brightnessHigh_ ? 10 : 7));
            }

            nextAnimationMs_ = now + 520;
        }
    }

    Symbol currentSymbol() const {
        return symbol_;
    }
    void setBrightness(uint8_t value){brightnessOverride_=value>15?15:value;matrix_.setBrightness(brightnessOverride_);}

    // Temporary frames never change symbol_ or write NVS. All show graphics
    // use the same upright coordinate system as the existing I/O/T letters.
    void showTemporaryFrame(const uint8_t frame[8]) {
        showcaseActive_ = true;
        if (!ready_) return;
        byte mounted[8];
        MatrixRotation::counterClockwise(frame, mounted);
        matrix_.showLedMatrix(mounted, 0, 0);
        matrix_.show();
    }

    void endShowcase(uint32_t now) {
        if (!showcaseActive_) return;
        showcaseActive_ = false;
        animationActive_ = false;
        pulseState_ = false;
        nextAnimationMs_ = now + 520;
        drawFinalFrame();
    }

private:
    ESP32_HT16K33 matrix_;
    bool ready_ = false;
    bool showcaseActive_ = false;

    Symbol symbol_ = Symbol::I;
    bool animationActive_ = false;
    bool pulseState_ = false;
    bool brightnessHigh_ = false;
    int8_t brightnessOverride_=-1;

    uint8_t animationFrame_ = 0;
    uint32_t nextAnimationMs_ = 0;

    uint8_t revealFrameCount() const {
        switch (symbol_) {
            case Symbol::I: return 3;
            case Symbol::O: return 2;
            case Symbol::T: return 3;
            case Symbol::HEART: return 2;
            default: return 1;
        }
    }

    void draw(const byte *frame) {
        if (!ready_ || frame == nullptr) {
            return;
        }

        byte buffer[8];
        if (symbol_ == Symbol::HEART) {
            for (uint8_t row = 0; row < 8; ++row) {
                buffer[row] = frame[row];
            }
        } else {
            MatrixRotation::counterClockwise(frame, buffer);
        }

        matrix_.showLedMatrix(buffer, 0, 0);
        matrix_.show();
    }

    void drawRevealFrame(uint8_t frameIndex) {
        switch (symbol_) {
            case Symbol::I:
                if (frameIndex == 0) draw(MatrixFrames::I_TOP);
                else if (frameIndex == 1) draw(MatrixFrames::I_PARTIAL);
                else draw(MatrixFrames::I_FULL);
                break;

            case Symbol::O:
                if (frameIndex == 0) draw(MatrixFrames::O_PARTIAL);
                else draw(MatrixFrames::O_FULL);
                break;

            case Symbol::T:
                if (frameIndex == 0) draw(MatrixFrames::T_TOP);
                else if (frameIndex == 1) draw(MatrixFrames::T_PARTIAL);
                else draw(MatrixFrames::T_FULL);
                break;

            case Symbol::HEART:
                if (frameIndex == 0) draw(MatrixFrames::HEART_SMALL);
                else draw(MatrixFrames::HEART_FULL);
                break;

            default:
                draw(MatrixFrames::BLANK);
                break;
        }
    }

    void drawFinalFrame() {
        switch (symbol_) {
            case Symbol::I: draw(MatrixFrames::I_FULL); break;
            case Symbol::O: draw(MatrixFrames::O_FULL); break;
            case Symbol::T: draw(MatrixFrames::T_FULL); break;
            case Symbol::HEART: draw(MatrixFrames::HEART_FULL); break;
            default: draw(MatrixFrames::BLANK); break;
        }
    }
};
