#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/MotorController.h"
#pragma once

#include <Arduino.h>
#include "../RobotConfig.h"

class MotorController {
public:
    bool begin() {
        pinMode(RobotPins::LEFT_DIR, OUTPUT);
        pinMode(RobotPins::RIGHT_DIR, OUTPUT);

        digitalWrite(RobotPins::LEFT_DIR, LOW);
        digitalWrite(RobotPins::RIGHT_DIR, LOW);

        const bool leftReady = ledcAttach(
            RobotPins::LEFT_PWM,
            MotorTuning::PWM_FREQUENCY_HZ,
            MotorTuning::PWM_RESOLUTION_BITS
        );

        const bool rightReady = ledcAttach(
            RobotPins::RIGHT_PWM,
            MotorTuning::PWM_FREQUENCY_HZ,
            MotorTuning::PWM_RESOLUTION_BITS
        );

        ready_ = leftReady && rightReady;
        stop();

        if (!ready_) {
            Serial.println("[MOTOR] ERROR: LEDC attach failed.");
        } else {
            Serial.println("[MOTOR] DRV8833 outputs ready.");
        }

        return ready_;
    }

    void stop() {
        manualTurnActive_ = false;
        digitalWrite(RobotPins::LEFT_DIR, LOW);
        digitalWrite(RobotPins::RIGHT_DIR, LOW);

        if (ready_) {
            ledcWrite(RobotPins::LEFT_PWM, 0);
            ledcWrite(RobotPins::RIGHT_PWM, 0);
        }
    }

    void forward() {
        drive(false, MotorTuning::FORWARD_PWM,
              false, MotorTuning::FORWARD_PWM);
    }

    void reverse() {
        drive(true, MotorTuning::REVERSE_PWM,
              true, MotorTuning::REVERSE_PWM);
    }

    void turnLeft() {
        drive(true, MotorTuning::TURN_PWM,
              false, MotorTuning::TURN_PWM);
    }

    void turnRight() {
        drive(false, MotorTuning::TURN_PWM,
              true, MotorTuning::TURN_PWM);
    }

    void turnLeftSmooth(uint32_t now) { startManualTurn(true, now); }
    void turnRightSmooth(uint32_t now) { startManualTurn(false, now); }

    void update(uint32_t now) {
        if (!manualTurnActive_ || !ready_) return;
        const uint32_t elapsed = now - turnStartedMs_;
        if (elapsed < MotorTuning::MANUAL_TURN_PAUSE_MS ||
            static_cast<uint32_t>(now - lastTurnUpdateMs_) < MotorTuning::MANUAL_TURN_UPDATE_MS)
            return;
        lastTurnUpdateMs_ = now;
        const uint32_t rampMs = elapsed - MotorTuning::MANUAL_TURN_PAUSE_MS;
        const uint8_t effort = rampMs >= MotorTuning::MANUAL_TURN_RAMP_MS ?
            MotorTuning::MANUAL_TURN_PWM :
            MotorTuning::MANUAL_TURN_PWM * rampMs / MotorTuning::MANUAL_TURN_RAMP_MS;
        if (effort == 0) return;

        // DRV8833 IN/IN control: reverse effort is 255 minus raw PWM.
        // Ramping raw PWM up from zero with DIR HIGH would start at full
        // reverse power. Keep both wheels at the same effective effort.
        const bool leftOK = ledcWrite(RobotPins::LEFT_PWM,
            manualTurnLeft_ ? 255 - effort : effort);
        const bool rightOK = ledcWrite(RobotPins::RIGHT_PWM,
            manualTurnLeft_ ? effort : 255 - effort);
        digitalWrite(RobotPins::LEFT_DIR, manualTurnLeft_ ? HIGH : LOW);
        digitalWrite(RobotPins::RIGHT_DIR, manualTurnLeft_ ? LOW : HIGH);
        if (!leftOK || !rightOK) {
            stop();
            Serial.println("[MOTOR] ERROR: turn PWM write failed; stopped.");
        }
    }

    // Wi-Fi drive uses effective wheel effort, preserving the existing IR methods.
    // Reverse DRV8833 effort is 255 - duty. This method is used only by BFCS.
    void networkDrive(uint8_t direction, uint8_t effort) {
        if (effort > 160) effort = 160;
        bool leftReverse = direction == 1 || direction == 2;
        bool rightReverse = direction == 1 || direction == 3;
        drive(leftReverse, leftReverse ? 255 - effort : effort,
              rightReverse, rightReverse ? 255 - effort : effort);
    }

    bool isReady() const {
        return ready_;
    }

    void networkDifferential(int16_t left,int16_t right) {
        left=left < -160?-160:left>160?160:left;right=right < -160?-160:right>160?160:right;
        // Zero effort must use DIR LOW/PWM 0, including at a pivot's inner wheel.
        drive(left<0,left<0?255+left:left,right<0,right<0?255+right:right);
    }

private:
    bool ready_ = false;
    bool manualTurnActive_ = false;
    bool manualTurnLeft_ = false;
    uint32_t turnStartedMs_ = 0;
    uint32_t lastTurnUpdateMs_ = 0;

    void startManualTurn(bool left, uint32_t now) {
        stop();
        if (!ready_) return;
        manualTurnLeft_ = left;
        turnStartedMs_ = lastTurnUpdateMs_ = now;
        manualTurnActive_ = true;
    }

    bool drive(bool leftReverse, uint8_t leftDuty,
               bool rightReverse, uint8_t rightDuty) {
        manualTurnActive_ = false;
        if (!ready_) {
            stop();
            return false;
        }

        digitalWrite(
            RobotPins::LEFT_DIR,
            leftReverse ? HIGH : LOW
        );

        digitalWrite(
            RobotPins::RIGHT_DIR,
            rightReverse ? HIGH : LOW
        );

        const bool leftOK =
            ledcWrite(RobotPins::LEFT_PWM, leftDuty);
        const bool rightOK =
            ledcWrite(RobotPins::RIGHT_PWM, rightDuty);

        if (!leftOK || !rightOK) {
            stop();
            Serial.println("[MOTOR] ERROR: PWM write failed; stopped.");
            return false;
        }

        return true;
    }
};
