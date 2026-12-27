#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
/*
 * BeetleBot IoT Fleet — shared firmware for Keyestudio KS5002 / KE3059
 * Target: ESP32-WROOM-32, Arduino-ESP32 core 3.1.3
 *
 * Set ROBOT_ID in RobotConfig.h to 1, 2, 3, or 4 before uploading.
 *
 * IR control:
 *   * then 1..4 : select one robot
 *   #           : broadcast to all robots
 *   arrows      : continuous manual movement while held
 *   OK          : stop
 *   1 .. 6      : showcase scenes (1..3 and solo 6 move the wheels)
 *   7 / 8 / 9 / 0 : I / O / T / heart
 */

#include <Arduino.h>
// This remote uses NEC. Other decoders only increase the noise surface.
#define DECODE_NEC
#include <IRremote.hpp>
#include <Preferences.h>
#include <stdio.h>

#include "RobotConfig.h"
#include "src/MotorController.h"
#include "src/LightingController.h"
#include "src/MatrixController.h"
#include "src/RoutineController.h"
#include "src/ShowcaseController.h"
#include "src/IRCommandFilter.h"
#include "src/MotionCalibration.h"

MotorController motors;
MotionCalibration motionCalibration(motors);
LightingController lights;
MatrixController matrix;
RoutineController routines(motors, lights);
RadarServoController head;
ShowcaseController showcase(motors, routines, matrix, lights, head);
IRCommandFilter irFilter;

// Opt in with -DBFCS_ENABLE_WIFI=1 after generating private provisioning.
#ifndef BFCS_ENABLE_WIFI
#define BFCS_ENABLE_WIFI 0
#endif
#if BFCS_ENABLE_WIFI
#include "src/fleet/RobotFleetClient.h"
#include "src/RobotSensors.h"
#include "src/RobotFunctions.h"
RobotSensors robotSensors;
RobotFunctions robotFunctions(motors,lights,matrix,head);
static void appendRobotTelemetry(JsonDocument&,uint32_t);
static void applyFleetCommand(const bfcs::Command&, uint32_t);
static void stopAllLocalMotion(uint32_t);
RobotFleetClient fleet(applyFleetCommand, stopAllLocalMotion,appendRobotTelemetry);
#endif

static bool selectedByRemote = false;
static bool broadcastMode = false;

static bool selectionPending = false;
static uint32_t selectionDeadlineMs = 0;

static bool manualMotionActive = false;
static uint32_t lastManualSignalMs = 0;
static uint32_t lastManualCode = 0;
static uint32_t rejectedIRFrames = 0;
static uint32_t lastRejectedIRCode = 0;
static uint32_t lastIRReceived = 0;
static uint32_t lastIRDiagnosticMs = 0;

static constexpr uint32_t MANUAL_RELEASE_TIMEOUT_MS = 320;
static constexpr uint32_t ROBOT_SELECTION_TIMEOUT_MS = 1500;

#line 74 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static bool isRobotActive();
#line 78 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void updateStatusLighting();
#line 82 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void stopAllLocalMotion(uint32_t now);
#line 96 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void servoStatus();
#line 102 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void servoConsoleCommand(const char* command, uint32_t now);
#line 179 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void pollServoConsole(uint32_t now);
#line 202 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void appendRobotTelemetry(JsonDocument& d,uint32_t now);
#line 209 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void prepareNetworkDrive(uint32_t now);
#line 214 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void applyFleetCommand(const bfcs::Command& command, uint32_t now);
#line 234 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static uint8_t robotIdFromCode(uint32_t code);
#line 244 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void applyManualMotion(uint32_t code, uint32_t now);
#line 289 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void handleIRCommand(uint32_t code, uint32_t now);
#line 445 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static void pollIR(uint32_t now);
#line 492 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
void setup();
#line 558 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
void loop();
#line 74 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/BeetleBot_IoT_Fleet.ino"
static bool isRobotActive() {
    return selectedByRemote || broadcastMode;
}

static void updateStatusLighting() {
    lights.showStatus(selectedByRemote, broadcastMode);
}

static void stopAllLocalMotion(uint32_t now) {
    motionCalibration.stop(now);
#if BFCS_ENABLE_WIFI
    robotFunctions.cancel(now);
#endif
    showcase.cancel(now);
    routines.cancel();
    motors.stop();
    head.center();
    lights.silence();
    manualMotionActive = false;
    lastManualCode = 0;
}

static void servoStatus() {
    Serial.printf("[SERVO] center=%d current=%d direction=%d output=%u saved=%u settled=%u limit=%d left=%d right=%d calibrating=%u\n",
        head.centerPulseUs(), head.currentPulseUs(), head.direction(),
        head.outputEnabled(), head.isCalibrated(), head.positionSettled(millis()), head.limitDegrees(), head.leftPulseUs(), head.rightPulseUs(), head.calibrationOnly());
}

static void servoConsoleCommand(const char* command, uint32_t now) {
    if(!strncmp(command,"MOTION ",7)) {
        uint32_t trial=0,duration=0;int left=0,right=0;
        if(!strcmp(command,"MOTION STOP"))stopAllLocalMotion(now);
        else if(MotionCalibration::parseRun(command,trial,left,right,duration)) {
            if(!motionCalibration.active()) {
#if BFCS_ENABLE_WIFI
                fleet.localStop(now);
#endif
                stopAllLocalMotion(now);
            }
            const char* result=motionCalibration.start(trial,left,right,duration,now);
            if(strcmp(result,"OK"))Serial.printf("[MOTION_ERROR] %s\n",result);
        } else if(MotionCalibration::parsePing(command,trial))motionCalibration.ping(trial,now);
        else if(strcmp(command,"MOTION STATUS"))Serial.println("[MOTION_ERROR] INVALID_COMMAND");
        const char* mac="unknown";
#if BFCS_ENABLE_WIFI
        const auto address=WiFi.macAddress();mac=address.c_str();
#endif
        Serial.printf("[MOTION] id=%u mac=%s active=%u trial=%lu elapsed_ms=%lu duration_ms=%lu left=%d right=%d result=%s\n",
            ROBOT_ID,mac,motionCalibration.active(),static_cast<unsigned long>(motionCalibration.trial()),
            static_cast<unsigned long>(motionCalibration.elapsed(now)),static_cast<unsigned long>(motionCalibration.duration()),
            motionCalibration.left(),motionCalibration.right(),motionCalibration.result());
        return;
    }
#if BFCS_ENABLE_WIFI
    if(!strcmp(command,"ROBOT STATUS")) {
        const auto& s=robotSensors.snapshot();
        Serial.printf("[ROBOT] id=%u mode=%s phase=%s motor_ready=%u left_dir=%d left_pwm=%lu right_dir=%d right_pwm=%lu\n",
            ROBOT_ID,bfcs::modeName(robotFunctions.mode()),robotFunctions.phaseName(),motors.isReady(),
            digitalRead(RobotPins::LEFT_DIR),static_cast<unsigned long>(ledcRead(RobotPins::LEFT_PWM)),
            digitalRead(RobotPins::RIGHT_DIR),static_cast<unsigned long>(ledcRead(RobotPins::RIGHT_PWM)));
        Serial.printf("[SENSORS] ready=%u settled=%u angle=%d valid=%u cm=%u age=%lu pings=%lu echoes=%lu timeouts=%lu width_us=%lu echo_pin=%d line=%u,%u\n",
            s.ready,head.positionSettled(now),head.commandedRelativeDegrees(),s.distanceValid,s.cm,
            static_cast<unsigned long>(now-s.distanceAt),static_cast<unsigned long>(robotSensors.pingCount()),
            static_cast<unsigned long>(robotSensors.echoCount()),static_cast<unsigned long>(robotSensors.timeoutCount()),
            static_cast<unsigned long>(robotSensors.lastWidthUs()),digitalRead(RobotPins::SONAR_ECHO),s.lineLeft,s.lineRight);
        return;
    }
#endif
    int value = 0;
    char extra = 0;
    bool accepted = false;
    if (!strcmp(command, "SERVO STATUS")) {
        servoStatus();
        return;
    }
    if (sscanf(command, "SERVO CENTER %d %c", &value, &extra) == 1) {
        stopAllLocalMotion(now);
        accepted = head.setCenterPulseUs(value);
    } else if (sscanf(command, "SERVO PULSE %d %c", &value, &extra) == 1) {
        stopAllLocalMotion(now);
        accepted = head.probePulseUs(value);
    } else if (sscanf(command, "SERVO POS %d %c", &value, &extra) == 1 && value >= -30 && value <= 30 && head.isReady()) {
        stopAllLocalMotion(now);
        head.setRelativeDegrees(value);
        accepted = head.outputEnabled();
    } else if (sscanf(command, "SERVO DIR %d %c", &value, &extra) == 1) {
        accepted = head.setDirection(value);
    } else if (!strcmp(command, "SERVO SAVE")) {
        accepted = head.saveCalibration();
    } else if (!strcmp(command, "SERVO OFF")) {
        stopAllLocalMotion(now);
        head.disableOutput();
        accepted = true;
    } else if (!strcmp(command, "SERVO TEST") && head.isCalibrated()) {
        stopAllLocalMotion(now);
        showcase.start(5, now, false);
        accepted = true;
    } else if (!strcmp(command, "SERVO CANCEL")) {
        stopAllLocalMotion(now);
        accepted = true;
    }
    Serial.println(accepted ? "[SERVO] Command accepted." : "[SERVO] Command rejected.");
    servoStatus();
}

static void pollServoConsole(uint32_t now) {
    static char command[48];
    static size_t length = 0;
    static bool overflow = false;
    for (int count = 0; count < 32 && Serial.available(); ++count) {
        const int ch = Serial.read();
        if (ch == '\r') continue;
        if (ch == '\n') {
            if (!overflow && length) {
                command[length] = 0;
                servoConsoleCommand(command, now);
            }
            length = 0;
            overflow = false;
        } else if (length < sizeof(command) - 1) {
            command[length++] = static_cast<char>(ch);
        } else {
            overflow = true;
        }
    }
}

#if BFCS_ENABLE_WIFI
static void appendRobotTelemetry(JsonDocument& d,uint32_t now){
    if(!strcmp(d["type"]|"","HELLO")){d["features"]=1;d["modes"]=robotFunctions.modeMask();d["effects"]=robotFunctions.effectMask();d["servo_limit"]=head.limitDegrees();return;}
    d["mr"]=robotFunctions.midi().received();d["mc"]=robotFunctions.midi().count();d["mp"]=robotFunctions.midi().playing();
    const auto& reading=robotSensors.snapshot();auto s=d["s"].to<JsonObject>();
    s["ready"]=reading.ready;s["hs"]=head.positionSettled(now);s["ok"]=s["hs"].as<bool>()&&reading.freshDistance(now,head.commandedRelativeDegrees());s["cm"]=s["ok"].as<bool>()?reading.cm:0;s["age"]=uint32_t(now-reading.distanceAt);
    s["angle"]=head.commandedRelativeDegrees();s["ll"]=reading.lineLeft;s["lr"]=reading.lineRight;s["al"]=reading.lightLeft;s["ar"]=reading.lightRight;d["ir"]=lastIRReceived;
}
static void prepareNetworkDrive(uint32_t now){
    if(showcase.isActive())stopAllLocalMotion(now);
    if(robotFunctions.active()){robotFunctions.stopMode();motors.stop();head.center();}
    manualMotionActive=false;lastManualCode=0;
}
static void applyFleetCommand(const bfcs::Command& command, uint32_t now) {
    if(motionCalibration.active()){stopAllLocalMotion(now);return;}
    if (command.action == bfcs::Action::Move) {
        prepareNetworkDrive(now);
        motors.networkDrive(static_cast<uint8_t>(command.direction), command.speed);
    } else if (command.action == bfcs::Action::Drive) {
        prepareNetworkDrive(now);
        motors.networkDifferential(command.left,command.right);
    } else if(command.action==bfcs::Action::Mode){
        stopAllLocalMotion(now);robotFunctions.start(command.mode,command.speed,command.threshold,now);
    } else if(command.action==bfcs::Action::Effect){
        if(showcase.isActive())stopAllLocalMotion(now);
        robotFunctions.effect(command,now);
    } else if (command.action == bfcs::Action::Routine) {
        stopAllLocalMotion(now);
        showcase.start(command.routine, now, false);
    }
}
#endif

static uint8_t robotIdFromCode(uint32_t code) {
    switch (code) {
        case IR_CODE_1: return 1;
        case IR_CODE_2: return 2;
        case IR_CODE_3: return 3;
        case IR_CODE_4: return 4;
        default: return 0;
    }
}

static void applyManualMotion(uint32_t code, uint32_t now) {
    // Full repeated frames must not keep restarting the turn's ramp.
    if (manualMotionActive && code == lastManualCode &&
        static_cast<uint32_t>(now - lastManualSignalMs) <= MANUAL_RELEASE_TIMEOUT_MS) {
        lastManualSignalMs = now;
        return;
    }
    stopAllLocalMotion(now);
    updateStatusLighting();

    bool accepted = true;

    switch (code) {
        case IR_CODE_UP:
            motors.forward();
            Serial.println("[MOTION] Manual forward");
            break;

        case IR_CODE_DOWN:
            motors.reverse();
            Serial.println("[MOTION] Manual reverse");
            break;

        case IR_CODE_LEFT:
            motors.turnLeftSmooth(now);
            Serial.println("[MOTION] Manual left");
            break;

        case IR_CODE_RIGHT:
            motors.turnRightSmooth(now);
            Serial.println("[MOTION] Manual right");
            break;

        default:
            accepted = false;
            break;
    }

    if (accepted) {
        manualMotionActive = true;
        lastManualSignalMs = now;
        lastManualCode = code;
    }
}

static void handleIRCommand(uint32_t code, uint32_t now) {
    if(motionCalibration.active()) {
        if(code!=IR_CODE_OK)return;
        motionCalibration.stop(now,"IR_STOP");
    }
    Serial.printf("[IR] 0x%08lX\n", static_cast<unsigned long>(code));

#if BFCS_ENABLE_WIFI
    if (code == IR_CODE_OK) { fleet.localStop(now); }
    else if (fleet.locksIR(now)) {
        // Keep local emergency STOP available; Wi-Fi motion has one owner.
        return;
    }
#endif

    // OK stops this unit even in standby or while entering a robot ID.
    if (code == IR_CODE_OK) {
        stopAllLocalMotion(now);
        selectionPending = false;
        updateStatusLighting();
        Serial.println("[MOTION] STOP");
        return;
    }

    // '*' starts an individual robot selection transaction.
    if (code == IR_CODE_STAR) {
        stopAllLocalMotion(now);

        broadcastMode = false;
        selectedByRemote = false;

        selectionPending = true;
        selectionDeadlineMs = now + ROBOT_SELECTION_TIMEOUT_MS;

        updateStatusLighting();
        Serial.println("[CONTROL] Select a robot: press 1, 2, 3, or 4.");
        return;
    }

    // '#' enables broadcast mode on every robot that receives the frame.
    if (code == IR_CODE_HASH) {
        stopAllLocalMotion(now);

        selectionPending = false;
        broadcastMode = true;
        selectedByRemote = false;

        updateStatusLighting();
        lights.beep(880, 90, now);
        Serial.println("[CONTROL] BROADCAST mode enabled.");
        return;
    }

    // While selection is pending, the next 1..4 selects the target robot.
    if (selectionPending) {
        const uint8_t requestedId = robotIdFromCode(code);

        if (requestedId != 0) {
            selectionPending = false;
            broadcastMode = false;
            selectedByRemote = (requestedId == ROBOT_ID);

            stopAllLocalMotion(now);
            updateStatusLighting();

            Serial.printf(
                "[CONTROL] Requested robot %u; this unit is robot %u: %s\n",
                requestedId,
                ROBOT_ID,
                selectedByRemote ? "SELECTED" : "IGNORED"
            );

            if (selectedByRemote) {
                lights.beep(1047, 100, now);
            }
            return;
        }

        // Do not interpret another key as an action while the selection
        // transaction is still waiting for a robot ID.
        if (static_cast<int32_t>(now - selectionDeadlineMs) < 0) {
            Serial.println("[CONTROL] Waiting for robot ID 1..4.");
            return;
        }

        selectionPending = false;
    }

    if (!isRobotActive()) {
        Serial.println("[CONTROL] Ignored: no robot selected.");
        return;
    }

    // Manual movement. Repeated NEC frames refresh the release watchdog.
    if (code == IR_CODE_UP ||
        code == IR_CODE_DOWN ||
        code == IR_CODE_LEFT ||
        code == IR_CODE_RIGHT) {
        applyManualMotion(code, now);
        return;
    }

    uint8_t scene = 0;
    switch (code) {
        case IR_CODE_1: scene = 1; break;
        case IR_CODE_2: scene = 2; break;
        case IR_CODE_3: scene = 3; break;
        case IR_CODE_4: scene = 4; break;
        case IR_CODE_5: scene = 5; break;
        case IR_CODE_6: scene = 6; break;
        default: break;
    }
    if (scene != 0) {
        stopAllLocalMotion(now);
        showcase.start(scene, now, broadcastMode);
        return;
    }

    // Matrix identity selection. Stored in ESP32 NVS by MatrixController.
    // A symbol key also ends the current show immediately.
    if (code == IR_CODE_7 || code == IR_CODE_8 ||
        code == IR_CODE_9 || code == IR_CODE_0) {
        stopAllLocalMotion(now);
        updateStatusLighting();
    }
    if (code == IR_CODE_7) {
        matrix.setSymbol(Symbol::I, true, now);
        lights.beep(784, 70, now);
        Serial.println("[DISPLAY] I");
        return;
    }

    if (code == IR_CODE_8) {
        matrix.setSymbol(Symbol::O, true, now);
        lights.beep(880, 70, now);
        Serial.println("[DISPLAY] O");
        return;
    }

    if (code == IR_CODE_9) {
        matrix.setSymbol(Symbol::T, true, now);
        lights.beep(988, 70, now);
        Serial.println("[DISPLAY] T");
        return;
    }

    if (code == IR_CODE_0) {
        matrix.setSymbol(Symbol::HEART, true, now);
        lights.beep(1175, 100, now);
        Serial.println("[DISPLAY] HEART");
        return;
    }

    Serial.println("[IR] Valid frame, but no action is mapped to this key.");
}

static void pollIR(uint32_t now) {
    if (!IrReceiver.decode()) {
        return;
    }

    // Copy before resuming: keep receiving while the display/NVS is updated.
    const auto decoded = IrReceiver.decodedIRData;
    IrReceiver.resume();
    const uint32_t raw = static_cast<uint32_t>(decoded.decodedRawData);
    const bool repeatFlag = (decoded.flags & IRDATA_FLAGS_IS_REPEAT) != 0;
    const bool shortRepeat = repeatFlag && decoded.rawlen == 4;
    const bool validProtocol = (decoded.protocol == NEC || decoded.protocol == NEC2) &&
        (shortRepeat || (decoded.rawlen == 68 && decoded.numberOfBits == 32));
    const bool hasError = (decoded.flags &
        (IRDATA_FLAGS_PARITY_FAILED | IRDATA_FLAGS_WAS_OVERFLOW)) != 0;

    bool knownCode = false;
    switch (raw) {
        case IR_CODE_UP: case IR_CODE_DOWN: case IR_CODE_LEFT: case IR_CODE_RIGHT:
        case IR_CODE_OK: case IR_CODE_STAR: case IR_CODE_HASH:
        case IR_CODE_1: case IR_CODE_2: case IR_CODE_3:
        case IR_CODE_4: case IR_CODE_5: case IR_CODE_6:
        case IR_CODE_7: case IR_CODE_8: case IR_CODE_9: case IR_CODE_0:
            knownCode = true;
            break;
        default: break;
    }

    const auto result = irFilter.accept(validProtocol, hasError, shortRepeat,
        repeatFlag, knownCode, raw, decoded.address, decoded.command, now);
    if (result == IRCommandFilter::Result::COMMAND) {
        lastIRReceived=raw;
        handleIRCommand(raw, now);
    } else if (result == IRCommandFilter::Result::HELD_FRAME) {
#if BFCS_ENABLE_WIFI
        if (fleet.locksIR(now)) return;
#endif
        if (manualMotionActive && irFilter.lastCode() == lastManualCode &&
            static_cast<uint32_t>(now - lastManualSignalMs) <= MANUAL_RELEASE_TIMEOUT_MS) {
            lastManualSignalMs = now;
        }
    } else {
        ++rejectedIRFrames;
        lastRejectedIRCode = raw;
    }
}

void setup() {
    Serial.begin(115200);
    delay(250);

    Serial.println();
    Serial.println("========================================");
    Serial.println("       BEETLEBOT IoT FLEET");
    Serial.println("========================================");
    Serial.printf("[BOOT] Robot ID: %u\n", static_cast<unsigned int>(ROBOT_ID));
    Serial.println("[BOOT] Target: ESP32-WROOM-32");
    Serial.println("[BOOT] Firmware: shared KS5002 / KE3059");

    if (!motors.begin()) {
        Serial.println("[FATAL] Motor PWM initialization failed.");
        while (true) {
            delay(1000);
        }
    }

    lights.begin();
    head.begin(millis(), RadarServoTuning::OUTPUT_ENABLED, true);
    if (!RadarServoTuning::OUTPUT_ENABLED)
        Serial.println("[SERVO] Output disabled: replacement servo awaits physical calibration.");

    // BB-001/002/003 always start with I/O/T, regardless of the saved symbol.
    const Symbol initialSymbol = ROBOT_ID <= 3 ? ROBOT_ROLE :
        matrix.loadSymbolOrDefault(ROBOT_ROLE);
    if (ROBOT_ID <= 3)
        Serial.printf("[BOOT] Startup symbol: %s (fixed on each boot).\n", ROBOT_ID == 1 ? "I" : ROBOT_ID == 2 ? "O" : "T");

    if (!matrix.begin(initialSymbol)) {
        Serial.println("[WARNING] Matrix initialization failed; other functions remain available.");
    }

    IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);

    selectedByRemote = false;
    broadcastMode = false;
    selectionPending = false;
    manualMotionActive = false;

    updateStatusLighting();

#if BFCS_ENABLE_WIFI
    robotSensors.begin();
    if (!fleet.begin(millis())) {
        stopAllLocalMotion(millis());
        Serial.println("[BFCS] Wi-Fi integration disabled: identity/NVS provisioning fault. IR remains available.");
    }
#endif

    Serial.println("[READY] Press '*' then robot ID 1..4.");
    Serial.println("[READY] Press '#' for broadcast.");
    Serial.println("[READY] Arrows move; OK stops.");
    Serial.println("[READY] 1..6 showcase; 7/8/9/0 symbols.");
    if (RadarServoTuning::OUTPUT_ENABLED)
        Serial.println("[READY] Servo centers automatically at boot; distance waits for settling. Radar 5: left 30, center, right 30, center.");
    else
        Serial.println("[READY] Servo disabled pending calibration; distance unavailable until the head is calibrated and enabled.");
    if (!RadarServoTuning::OUTPUT_ENABLED)
        Serial.println("[READY] USB SERVO PULSE <500..2500> enables manual calibration on GPIO4; automatic angles stay disabled.");
    Serial.println("[READY] USB calibration: SERVO STATUS, PULSE <us>, CENTER <us>, POS <deg>, DIR <-1|1>, SAVE, TEST, CANCEL, OFF.");
    Serial.println("[READY] Lab 6: solo pivots; broadcast keeps wheels stopped.");
    Serial.println("[READY] Manual turns: effort 90/255, 200 ms ramp, 40 ms pause.");
}

void loop() {
    uint32_t now = millis();
    const bool trialWasActive=motionCalibration.active();
    motionCalibration.tick(now);
    if(trialWasActive&&!motionCalibration.active())servoConsoleCommand("MOTION STATUS",now);
    pollServoConsole(now);

#if BFCS_ENABLE_WIFI
    robotSensors.update(now,head.commandedRelativeDegrees(),head.positionSettled(now));
    fleet.tick(now, showcase.isActive(),robotFunctions.active());
#endif
    now = millis();
    pollIR(now);

    if (selectionPending &&
        static_cast<int32_t>(now - selectionDeadlineMs) >= 0) {
        selectionPending = false;
        Serial.println("[CONTROL] Robot selection timed out.");
        updateStatusLighting();
    }

    if (manualMotionActive &&
        static_cast<uint32_t>(now - lastManualSignalMs) >
            MANUAL_RELEASE_TIMEOUT_MS) {
        motors.stop();
        manualMotionActive = false;
        updateStatusLighting();
        Serial.println("[SAFETY] Manual movement timeout — motors stopped.");
    }

#if BFCS_ENABLE_WIFI
    fleet.checkWatchdog(millis());
#endif
#if BFCS_ENABLE_WIFI
    robotFunctions.update(millis(),robotSensors.snapshot());
#endif
    const bool showWasActive = showcase.isActive();
    routines.update(now);
    showcase.update(now);
    head.update(now);
    motors.update(now);

    if (showWasActive && !showcase.isActive()) {
        updateStatusLighting();
    }

    matrix.update(now);
    lights.update(now);

    if (rejectedIRFrames != 0 && static_cast<uint32_t>(now - lastIRDiagnosticMs) >= 1000) {
        Serial.printf("[IR FILTER] Rejected %lu noisy/unmapped frames; last raw=0x%08lX.\n",
            static_cast<unsigned long>(rejectedIRFrames),
            static_cast<unsigned long>(lastRejectedIRCode));
        rejectedIRFrames = 0;
        lastIRDiagnosticMs = now;
    }
}

