#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/RoutineController.h"
#pragma once

#include <Arduino.h>
#include "MotorController.h"
#include "LightingController.h"

enum class RoutineMotion : uint8_t {
    STOP,
    FORWARD,
    REVERSE,
    LEFT,
    RIGHT
};

struct RoutineStep {
    RoutineMotion motion;
    uint16_t durationMs;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint16_t toneHz;
};

namespace RoutineSteps {
    static const RoutineStep GREETING[] = {
        {RoutineMotion::FORWARD, 420, 0, 110, 180, 0},
        {RoutineMotion::STOP,    120, 0, 110, 180, 0},
        {RoutineMotion::REVERSE, 330, 0, 160, 100, 0},
        {RoutineMotion::STOP,    100, 0, 160, 100, 0},
        {RoutineMotion::LEFT,    280, 180, 90, 0, 0},
        {RoutineMotion::RIGHT,   280, 180, 0, 100, 0},
        {RoutineMotion::STOP,    160, 0, 0, 0, 0}
    };

    static const RoutineStep SPIN[] = {
        {RoutineMotion::LEFT,  850, 0, 90, 190, 0},
        {RoutineMotion::STOP,  120, 0, 90, 190, 0},
        {RoutineMotion::RIGHT, 850, 180, 0, 130, 0},
        {RoutineMotion::STOP,  200, 0, 0, 0, 0}
    };

    static const RoutineStep DANCE[] = {
        {RoutineMotion::FORWARD, 230, 180, 0, 30, 0},
        {RoutineMotion::LEFT,    230, 180, 80, 0, 0},
        {RoutineMotion::REVERSE, 230, 0, 130, 60, 0},
        {RoutineMotion::RIGHT,   230, 0, 80, 180, 0},
        {RoutineMotion::FORWARD, 230, 180, 0, 120, 0},
        {RoutineMotion::RIGHT,   230, 0, 150, 160, 0},
        {RoutineMotion::REVERSE, 230, 100, 0, 180, 0},
        {RoutineMotion::LEFT,    230, 180, 100, 0, 0},
        {RoutineMotion::STOP,    180, 0, 0, 0, 0}
    };
}

class RoutineController {
public:
    RoutineController(MotorController &motors,
                      LightingController &lights)
        : motors_(motors), lights_(lights) {}

    void start(uint8_t routineId, uint32_t now, bool ownEffects = true) {
        cancel();
        ownEffects_ = ownEffects;

        switch (routineId) {
            case 1:
                steps_ = RoutineSteps::GREETING;
                stepCount_ = sizeof(RoutineSteps::GREETING) /
                             sizeof(RoutineSteps::GREETING[0]);
                break;

            case 2:
                steps_ = RoutineSteps::SPIN;
                stepCount_ = sizeof(RoutineSteps::SPIN) /
                             sizeof(RoutineSteps::SPIN[0]);
                break;

            case 3:
                steps_ = RoutineSteps::DANCE;
                stepCount_ = sizeof(RoutineSteps::DANCE) /
                             sizeof(RoutineSteps::DANCE[0]);
                break;

            default:
                Serial.println("[ROUTINE] Invalid routine ID.");
                return;
        }

        active_ = true;
        stepIndex_ = 0;
        if (ownEffects_) lights_.beep(880, 75, now);
        applyCurrentStep(now);
    }

    void update(uint32_t now) {
        if (!active_ || steps_ == nullptr) {
            return;
        }

        if (static_cast<uint32_t>(now - stepStartedMs_) <
            steps_[stepIndex_].durationMs) {
            return;
        }

        ++stepIndex_;

        if (stepIndex_ >= stepCount_) {
            motors_.stop();
            active_ = false;
            steps_ = nullptr;
            if (ownEffects_) lights_.beep(1175, 90, now);
            Serial.println("[ROUTINE] Complete.");
            return;
        }

        applyCurrentStep(now);
    }

    void cancel() {
        if (active_) {
            motors_.stop();
            active_ = false;
            steps_ = nullptr;
            stepIndex_ = 0;
            stepCount_ = 0;
            Serial.println("[ROUTINE] Cancelled.");
        }
    }

    bool isActive() const {
        return active_;
    }

private:
    MotorController &motors_;
    LightingController &lights_;

    const RoutineStep *steps_ = nullptr;
    size_t stepCount_ = 0;
    size_t stepIndex_ = 0;
    uint32_t stepStartedMs_ = 0;
    bool active_ = false;
    bool ownEffects_ = true;

    void applyCurrentStep(uint32_t now) {
        const RoutineStep &step = steps_[stepIndex_];

        switch (step.motion) {
            case RoutineMotion::STOP:
                motors_.stop();
                break;

            case RoutineMotion::FORWARD:
                motors_.forward();
                break;

            case RoutineMotion::REVERSE:
                motors_.reverse();
                break;

            case RoutineMotion::LEFT:
                motors_.turnLeft();
                break;

            case RoutineMotion::RIGHT:
                motors_.turnRight();
                break;
        }

        if (ownEffects_) lights_.setColor(step.red, step.green, step.blue);

        if (ownEffects_ && step.toneHz > 0) {
            lights_.beep(step.toneHz, 70, now);
        }

        stepStartedMs_ = now;
    }
};
