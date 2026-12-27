#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/RadarServoController.h"
#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "../RobotConfig.h"

class RadarServoController {
public:
    bool begin(uint32_t now, bool enablePwm = true, bool centerOnBoot = false) {
        disableOutput();
        ready_ = enablePwm;
        automaticEnabled_ = enablePwm;
        calibrationOnly_ = false;
        lastUpdateMs_ = now;
        diagnosticProbe_ = false;
        commandedDegrees_ = targetDegrees_ = 0;
        if (enablePwm) {
            loadCalibration();
        } else {
            // A replacement unit has no measured calibration. These are raw
            // diagnostic bounds and a nominal initial pulse, not measured angles.
            leftPulseUs_ = 500;
            centerPulseUs_ = 1500;
            rightPulseUs_ = 2500;
            calibrated_ = false;
        }
        currentPulseUs_ = targetPulseUs_ = centerPulseUs_;
        if (enablePwm) {
            Serial.printf("[SERVO] GPIO%u calibration: left=%d center=%d right=%d us.\n",
                RobotPins::RADAR_SERVO, leftPulseUs_, centerPulseUs_, rightPulseUs_);
        } else {
            Serial.println("[SERVO] PWM output disabled; calibration not applied.");
        }
        if (enablePwm && centerOnBoot && attachOutput(now)) {
            startupPending_ = true;
            startupAt_ = now;
            Serial.printf("[SERVO] Startup centering commanded at %d us; waiting %lu ms (no angle feedback).\n",
                centerPulseUs_, static_cast<unsigned long>(RadarServoTuning::STARTUP_CENTER_MS));
        }
        return ready_;
    }

    void setRelativeDegrees(int degrees) {
        if (!isReady()) return;
        diagnosticProbe_ = false;
        targetDegrees_ = clamp(degrees);
        targetPulseUs_ = centerPulseUs_ + direction() * degreesToPulse(targetDegrees_);
        attachOutput(millis());
    }

    void center() {
        if (calibrationOnly_) return;
        diagnosticProbe_ = false;
        targetDegrees_ = 0;
        targetPulseUs_ = centerPulseUs_;
    }

    void disableOutput() {
        if (attached_) ledcDetach(RobotPins::RADAR_SERVO);
        attached_ = startupPending_ = false;
        settling_ = true;
        digitalWrite(RobotPins::RADAR_SERVO, LOW);
        pinMode(RobotPins::RADAR_SERVO, OUTPUT);
    }

    bool setCenterPulseUs(int pulseUs) {
        if (!isReady() || !validCalibration(leftPulseUs_, pulseUs, rightPulseUs_)) return false;
        centerPulseUs_ = pulseUs;
        calibrated_ = false;
        center();
        return attachOutput(millis());
    }

    bool probePulseUs(int pulseUs) {
        if (pulseUs < 500 || pulseUs > 2500) return false;
        if (!ready_ && !automaticEnabled_) {
            // Explicit USB pulse commands can initialize calibration without
            // enabling scenes, relative-angle commands or startup centering.
            ready_ = true;
            calibrationOnly_ = true;
            calibrated_ = false;
        }
        if ((!calibrationOnly_ && !isReady()) || !ready_ ||
            pulseUs < minimumPulseUs() || pulseUs > maximumPulseUs()) return false;
        targetPulseUs_ = pulseUs;
        diagnosticProbe_ = true;
        targetDegrees_ = relativeDegrees(pulseUs);
        calibrated_ = false;
        return attachOutput(millis());
    }

    bool setDirection(int value) {
        if (!isReady()) return false;
        if ((value != -1 && value != 1) || !atCenter()) return false;
        if (value != direction()) {
            const int previousLeft = leftPulseUs_;
            leftPulseUs_ = rightPulseUs_;
            rightPulseUs_ = previousLeft;
        }
        calibrated_ = false;
        return true;
    }

    bool saveCalibration() {
        if (calibrationOnly_) return false; // Raw bounds are not a calibration.
        if (!attached_ || !atCenter()) return false;
        const Calibration record{2, RadarServoTuning::CALIBRATION_REVISION,
            leftPulseUs_, centerPulseUs_, rightPulseUs_};
        Preferences preferences;
        if (!preferences.begin("bfcs-servo", false)) return false;
        const bool saved = preferences.putBytes("cal", &record, sizeof(record)) == sizeof(record);
        preferences.end();
        calibrated_ = saved;
        return saved;
    }

    bool isReady() const { return ready_ && !startupPending_ && !calibrationOnly_; }
    bool calibrationOnly() const { return calibrationOnly_; }
    bool outputEnabled() const { return attached_; }
    bool isCalibrated() const { return calibrated_; }
    bool atCenter() const {
        return !calibrationOnly_ && !startupPending_ && currentPulseUs_ == centerPulseUs_ && targetPulseUs_ == centerPulseUs_;
    }
    bool positionSettled(uint32_t) const {
        return isReady() && attached_ && !diagnosticProbe_ && !settling_ && currentPulseUs_ == targetPulseUs_;
    }
    int leftPulseUs() const { return leftPulseUs_; }
    int centerPulseUs() const { return centerPulseUs_; }
    int rightPulseUs() const { return rightPulseUs_; }
    int currentPulseUs() const { return currentPulseUs_; }
    int direction() const { return leftPulseUs_ > rightPulseUs_ ? -1 : 1; }
    int limitDegrees() const {
        int marginUs = centerPulseUs_ - minimumPulseUs();
        if (maximumPulseUs() - centerPulseUs_ < marginUs) marginUs = maximumPulseUs() - centerPulseUs_;
        const int available = marginUs * RadarServoTuning::NOMINAL_RANGE_DEGREES / RadarServoTuning::PULSE_RANGE_US;
        return available < RadarServoTuning::LIMIT_DEGREES ? available : RadarServoTuning::LIMIT_DEGREES;
    }
    // Command estimate only. This servo does not report its physical angle.
    int commandedRelativeDegrees() const { return commandedDegrees_; }

    void update(uint32_t now) {
        if (!ready_ || !attached_) return;
        if (startupPending_) {
            if (uint32_t(now - startupAt_) < RadarServoTuning::STARTUP_CENTER_MS) return;
            startupPending_ = false;
            Serial.printf("[SERVO] Startup center wait complete at %d us; physical position is unmeasured.\n", centerPulseUs_);
        }
        const uint32_t elapsed = now - lastUpdateMs_;
        if (elapsed < RadarServoTuning::STEP_MS) return;
        lastUpdateMs_ = now - elapsed % RadarServoTuning::STEP_MS;
        if (currentPulseUs_ == targetPulseUs_) {
            // A cached loop timestamp may precede a just-written PWM command.
            // Latch settling in update, rather than treating unsigned underflow
            // as a completed wait. The latch also survives long stationary runs.
            if (int32_t(now - lastWriteMs_) >= int32_t(RadarServoTuning::SETTLE_MS)) settling_ = false;
            return;
        }
        constexpr int stepUs = RadarServoTuning::PULSE_RANGE_US / RadarServoTuning::NOMINAL_RANGE_DEGREES;
        int step = targetPulseUs_ - currentPulseUs_;
        if (step > stepUs) step = stepUs;
        if (step < -stepUs) step = -stepUs;
        currentPulseUs_ += step;
        commandedDegrees_ = currentPulseUs_ == targetPulseUs_ ? targetDegrees_ : relativeDegrees(currentPulseUs_);
        writePulse(now);
    }

private:
    struct Calibration {
        uint32_t version, revision;
        int32_t leftUs, centerUs, rightUs;
    };
    struct LegacyCalibration { uint32_t version; int32_t centerUs, direction; };
    bool ready_ = false, attached_ = false, calibrated_ = false, startupPending_ = false;
    bool automaticEnabled_ = false, calibrationOnly_ = false;
    bool diagnosticProbe_ = false;
    bool settling_ = true;
    int leftPulseUs_ = RadarServoTuning::LEFT_PULSE_US;
    int centerPulseUs_ = RadarServoTuning::CENTER_PULSE_US;
    int rightPulseUs_ = RadarServoTuning::RIGHT_PULSE_US;
    int currentPulseUs_ = RadarServoTuning::CENTER_PULSE_US;
    int targetPulseUs_ = RadarServoTuning::CENTER_PULSE_US;
    int commandedDegrees_ = 0, targetDegrees_ = 0;
    uint32_t lastUpdateMs_ = 0, lastWriteMs_ = 0, startupAt_ = 0;

    int minimumPulseUs() const { return leftPulseUs_ < rightPulseUs_ ? leftPulseUs_ : rightPulseUs_; }
    int maximumPulseUs() const { return leftPulseUs_ > rightPulseUs_ ? leftPulseUs_ : rightPulseUs_; }
    static int degreesToPulse(int degrees) {
        return degrees * static_cast<int>(RadarServoTuning::PULSE_RANGE_US) / RadarServoTuning::NOMINAL_RANGE_DEGREES;
    }
    int clamp(int degrees) const {
        const int limit = limitDegrees();
        if (degrees < -limit) return -limit;
        if (degrees > limit) return limit;
        return degrees;
    }
    int relativeDegrees(int pulseUs) const {
        int numerator = direction() * (pulseUs - centerPulseUs_) * RadarServoTuning::NOMINAL_RANGE_DEGREES;
        const int halfRange = RadarServoTuning::PULSE_RANGE_US / 2;
        numerator += numerator < 0 ? -halfRange : halfRange;
        return clamp(numerator / RadarServoTuning::PULSE_RANGE_US);
    }
    static bool validCalibration(int left, int center, int right) {
        if (left < 500 || left > 2500 || right < 500 || right > 2500 || left == right) return false;
        return left < right ? left <= center && center <= right : right <= center && center <= left;
    }
    void loadCalibration() {
        leftPulseUs_ = RadarServoTuning::LEFT_PULSE_US;
        centerPulseUs_ = RadarServoTuning::CENTER_PULSE_US;
        rightPulseUs_ = RadarServoTuning::RIGHT_PULSE_US;
        calibrated_ = RadarServoTuning::CALIBRATION_MEASURED;
        Preferences preferences;
        if (!preferences.begin("bfcs-servo", true)) return;
        const size_t length = preferences.getBytesLength("cal");
        Calibration record{};
        if (length == sizeof(record) && preferences.getBytes("cal", &record, sizeof(record)) == sizeof(record) &&
            record.version == 2 && record.revision == RadarServoTuning::CALIBRATION_REVISION &&
            validCalibration(record.leftUs, record.centerUs, record.rightUs)) {
            leftPulseUs_ = record.leftUs;
            centerPulseUs_ = record.centerUs;
            rightPulseUs_ = record.rightUs;
            calibrated_ = true;
        } else if (!RadarServoTuning::CALIBRATION_MEASURED && length == sizeof(LegacyCalibration)) {
            LegacyCalibration old{};
            if (preferences.getBytes("cal", &old, sizeof(old)) == sizeof(old) && old.version == 1 &&
                old.centerUs >= 500 && old.centerUs <= 2500 && (old.direction == -1 || old.direction == 1)) {
                leftPulseUs_ = old.direction == -1 ? 2500 : 500;
                rightPulseUs_ = old.direction == -1 ? 500 : 2500;
                centerPulseUs_ = old.centerUs;
                calibrated_ = true;
            }
        }
        preferences.end();
    }
    bool attachOutput(uint32_t now) {
        if (attached_) return true;
        attached_ = ledcAttachChannel(RobotPins::RADAR_SERVO, RadarServoTuning::FREQUENCY_HZ,
            RadarServoTuning::RESOLUTION_BITS, RadarServoTuning::PWM_CHANNEL);
        if (!attached_) {
            ready_ = false;
            Serial.println("[SERVO] PWM attach failed; output disabled.");
            return false;
        }
        if (!calibrationOnly_) currentPulseUs_ = centerPulseUs_;
        commandedDegrees_ = 0;
        writePulse(now);
        return attached_;
    }
    void writePulse(uint32_t now) {
        constexpr uint32_t maxDuty = (1UL << RadarServoTuning::RESOLUTION_BITS) - 1;
        const uint32_t duty = (currentPulseUs_ * maxDuty + 10000UL) / 20000UL;
        if (ledcWrite(RobotPins::RADAR_SERVO, duty)) {
            lastWriteMs_ = now;
            settling_ = true;
        } else {
            disableOutput();
            ready_ = false;
            Serial.println("[SERVO] PWM write failed; output disabled.");
        }
    }
};
