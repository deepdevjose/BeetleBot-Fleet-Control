#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/RobotConfig.h"
#pragma once

#include <Arduino.h>
#include "src/MatrixFrames.h"
#include "src/RadarScan.h"

// ============================================================
// CHANGE THIS VALUE BEFORE UPLOADING TO EACH ROBOT
// 1 = I, 2 = O, 3 = T, 4 = HEART (default identity only)
// ============================================================
#ifndef ROBOT_ID
#define ROBOT_ID 1
#endif

static_assert(ROBOT_ID >= 1 && ROBOT_ID <= 4,
              "ROBOT_ID must be 1, 2, 3, or 4.");
constexpr Symbol ROBOT_ROLE = static_cast<Symbol>(ROBOT_ID - 1);

namespace RobotPins {
    constexpr uint8_t IR_RECEIVE = 19;

    constexpr uint8_t LEFT_DIR = 33;
    constexpr uint8_t LEFT_PWM = 26;

    constexpr uint8_t RIGHT_DIR = 32;
    constexpr uint8_t RIGHT_PWM = 25;

    constexpr uint8_t MATRIX_SDA = 21;
    constexpr uint8_t MATRIX_SCL = 22;
    constexpr uint8_t MATRIX_ADDRESS = 0x70;

    // Integrated RGB LED on the ESP32-S3-DevKitC-1.
    // The external four-pixel strip is not used by this firmware build.
    constexpr uint8_t RGB_DATA = 48;
    constexpr uint8_t RGB_COUNT = 1;

    constexpr uint8_t BUZZER = 2;
    // Head servo on GPIO4, confirmed on the installed BB-001 connector.
    constexpr uint8_t RADAR_SERVO = 4;
    // Identical factory ESP32 mappings in the official KS5002 and KE3059 guides.
    constexpr uint8_t SONAR_TRIG=5,SONAR_ECHO=18;
    constexpr uint8_t LINE_LEFT=17,LINE_RIGHT=16;
    constexpr uint8_t LIGHT_LEFT=34,LIGHT_RIGHT=35; // ADC1: usable while Wi-Fi is active.
}

namespace RadarServoTuning {
    // Set by the per-device build configuration while a replacement servo
    // awaits physical calibration. Existing builds keep their normal behavior.
#ifndef BFCS_SERVO_ENABLED
#define BFCS_SERVO_ENABLED 1
#endif
    constexpr bool OUTPUT_ENABLED = BFCS_SERVO_ENABLED != 0;
    constexpr int CENTER_DEGREES = 90;
    constexpr int LIMIT_DEGREES = 30;
    // Nominal 180-degree head servo: 500..2500 us over 0..180 degrees.
    struct PulseProfile { uint16_t leftUs, centerUs, rightUs; };
    // Measured on each robot, indexed by ROBOT_ID - 1.
    constexpr PulseProfile PULSE_PROFILES[] = {
        {1995, 1205, 500},
        {1985, 1141, 500},
        {2500, 2003, 1289},
        {1831, 1430, 1023}, // Replacement KS5002, user measured 2026-11-23.
    };
    constexpr PulseProfile PULSE_PROFILE = PULSE_PROFILES[ROBOT_ID - 1];
    constexpr uint16_t LEFT_PULSE_US = PULSE_PROFILE.leftUs;
    constexpr uint16_t CENTER_PULSE_US = PULSE_PROFILE.centerUs;
    constexpr uint16_t RIGHT_PULSE_US = PULSE_PROFILE.rightUs;
    constexpr bool CALIBRATION_MEASURED = true;
    constexpr uint32_t CALIBRATION_REVISION = CALIBRATION_MEASURED ? (ROBOT_ID == 4 ? 2 : 1) : 0;
    constexpr uint16_t PULSE_RANGE_US = 2000;
    constexpr uint16_t NOMINAL_RANGE_DEGREES = 180;
    constexpr uint32_t FREQUENCY_HZ = 50;
    constexpr uint8_t RESOLUTION_BITS = 16;
    // Reserve a separate channel. The distinct 50 Hz / 16-bit configuration
    // gets its own timer on the validated core; older cores map channel 6 to
    // timer 3. Keep the paired channel 7 free of unrelated PWM.
    constexpr uint8_t PWM_CHANNEL = 6;
    constexpr uint32_t STEP_MS = 40;
    constexpr uint32_t STARTUP_CENTER_MS = 2000;
    constexpr uint32_t SETTLE_MS = 180;
}

namespace MotorTuning {
    // Start from Keyestudio's IR car example value.
    // Adjust per robot if one motor is mechanically different.
    constexpr uint8_t FORWARD_PWM = 150;
    constexpr uint8_t REVERSE_PWM = 150;
    constexpr uint8_t TURN_PWM = 150;

    // The arrows and scene 6's solo opening use this gentler pivot profile.
    // This is effective motor drive, not the raw PWM value when DIR is HIGH.
    constexpr uint8_t MANUAL_TURN_PWM = 90;
    constexpr uint32_t MANUAL_TURN_RAMP_MS = 200;
    constexpr uint32_t MANUAL_TURN_PAUSE_MS = 40;
    constexpr uint32_t MANUAL_TURN_UPDATE_MS = 20;

    constexpr uint32_t PWM_FREQUENCY_HZ = 1200;
    constexpr uint8_t PWM_RESOLUTION_BITS = 8;
}

namespace AutonomousTuning {
    // Factory line modules report HIGH on black. Change only after measuring
    // the installed sensors on black/white; telemetry reports this logical value.
    constexpr int LINE_ACTIVE_LEVEL = HIGH;
    constexpr uint8_t LINE_TURN_PWM = 100;
    constexpr uint32_t LINE_RECOVERY_MS = 300;

}

namespace IRCode {
    // Direction keys and OK: documented by Keyestudio.
    constexpr uint32_t UP = 0xB946FF00UL;
    constexpr uint32_t DOWN = 0xEA15FF00UL;
    constexpr uint32_t LEFT = 0xBB44FF00UL;
    constexpr uint32_t RIGHT = 0xBC43FF00UL;
    constexpr uint32_t OK = 0xBF40FF00UL;

    // Numeric / function keys for the common 17-key NEC remote.
    // The firmware prints every received raw code so these can be
    // verified against the actual remote before fleet deployment.
    constexpr uint32_t KEY_1 = 0xE916FF00UL;
    constexpr uint32_t KEY_2 = 0xE619FF00UL;
    constexpr uint32_t KEY_3 = 0xF20DFF00UL;
    constexpr uint32_t KEY_4 = 0xF30CFF00UL;
    constexpr uint32_t KEY_5 = 0xE718FF00UL;
    constexpr uint32_t KEY_6 = 0xA15EFF00UL;
    constexpr uint32_t KEY_7 = 0xF708FF00UL;
    constexpr uint32_t KEY_8 = 0xE31CFF00UL;
    constexpr uint32_t KEY_9 = 0xA55AFF00UL;
    constexpr uint32_t KEY_0 = 0xAD52FF00UL;

    constexpr uint32_t STAR = 0xBD42FF00UL;
    constexpr uint32_t HASH = 0xB54AFF00UL;
}

// Convenient aliases used by the main sketch.
constexpr uint8_t IR_RECEIVE_PIN = RobotPins::IR_RECEIVE;
constexpr uint32_t IR_CODE_UP = IRCode::UP;
constexpr uint32_t IR_CODE_DOWN = IRCode::DOWN;
constexpr uint32_t IR_CODE_LEFT = IRCode::LEFT;
constexpr uint32_t IR_CODE_RIGHT = IRCode::RIGHT;
constexpr uint32_t IR_CODE_OK = IRCode::OK;
constexpr uint32_t IR_CODE_1 = IRCode::KEY_1;
constexpr uint32_t IR_CODE_2 = IRCode::KEY_2;
constexpr uint32_t IR_CODE_3 = IRCode::KEY_3;
constexpr uint32_t IR_CODE_4 = IRCode::KEY_4;
constexpr uint32_t IR_CODE_5 = IRCode::KEY_5;
constexpr uint32_t IR_CODE_6 = IRCode::KEY_6;
constexpr uint32_t IR_CODE_7 = IRCode::KEY_7;
constexpr uint32_t IR_CODE_8 = IRCode::KEY_8;
constexpr uint32_t IR_CODE_9 = IRCode::KEY_9;
constexpr uint32_t IR_CODE_0 = IRCode::KEY_0;
constexpr uint32_t IR_CODE_STAR = IRCode::STAR;
constexpr uint32_t IR_CODE_HASH = IRCode::HASH;

namespace ShowcaseTuning {
    // An 8x8 display reads best with one character/symbol at a time.
    constexpr uint16_t FRAME_MS = RadarScan::FRAME_MS;
    constexpr uint16_t NOTE_MS = 240;
    constexpr char LAB_MESSAGE[] = "SMART MANUFACTURING & AUTONOMOUS SYSTEMS LAB   IOT";
    constexpr uint32_t SYMBOL_TICKS = 26;
    constexpr uint32_t SIGNATURE_SCROLL_TICKS = 4 * SYMBOL_TICKS;
    constexpr uint32_t FLEET_BEAT_TICKS = 6;
    constexpr uint32_t FLEET_WAVE_TICKS = 4 * FLEET_BEAT_TICKS + 8;
    constexpr uint32_t RADAR_SCAN_TICKS = RadarScan::SWEEP_MS / FRAME_MS;
    constexpr uint32_t RADAR_LOCK_TICKS = 12;
    constexpr uint32_t LAB_INTRO_TICKS = 36;
    constexpr uint32_t LAB_TITLE_TICKS = 8 + 6 * (sizeof(LAB_MESSAGE) - 1);
    constexpr uint32_t LAB_FINALE_TICK = LAB_INTRO_TICKS + LAB_TITLE_TICKS;

    inline uint32_t waveOffset(bool group) {
        return group ? (ROBOT_ID - 1) * FLEET_BEAT_TICKS : 0;
    }

    inline bool inWaveBeat(uint32_t tick, bool group) {
        const uint32_t start = waveOffset(group);
        return tick >= start && tick < start + FLEET_BEAT_TICKS;
    }
}
