#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/firmware_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include "../BeetleBot_IoT_Fleet.ino"

static bool moving() {
    return fakeDuty[RobotPins::LEFT_PWM] || fakeDuty[RobotPins::RIGHT_PWM];
}

static void advance(uint32_t now) { fakeNow = now; loop(); }

static void frame(uint32_t code, uint32_t now, uint8_t flags = 0,
                  decode_type_t protocol = NEC, uint16_t rawlen = 68) {
    IrReceiver.decodedIRData = {code, 0, static_cast<uint16_t>((code >> 16) & 0xFF),
                              rawlen, 32, flags, protocol};
    IrReceiver.available = true;
    advance(now);
}

static void held(uint32_t precedingCode, uint32_t now, decode_type_t protocol = NEC) {
    frame(precedingCode, now, IRDATA_FLAGS_IS_REPEAT, protocol, 4);
}

static void assertIdentityFrame(Symbol value) {
    uint8_t logical[8], expected[8];
    ShowcaseFrames::symbol(value, logical);
    MatrixRotation::counterClockwise(logical, expected);
    assert(std::memcmp(expected, fakeMatrix, 8) == 0);
}

int main() {
    if (ROBOT_ID <= 3) fakeStoredSymbol = static_cast<uint8_t>(Symbol::HEART);
    setup();
    if (ROBOT_ID <= 3) {
        assert(matrix.currentSymbol() == ROBOT_ROLE);
        assert(fakeStoredSymbol == static_cast<uint8_t>(Symbol::HEART));
        assert(fakeNvsWrites == 0); // Choosing the boot symbol does not rewrite NVS.
    }
    assert(!head.isReady() && head.outputEnabled());
    assert(head.currentPulseUs() == RadarServoTuning::CENTER_PULSE_US);
    assert(fakePwmAttachCount[RobotPins::RADAR_SERVO] == 1);
    const auto bootWrites=fakePwmWriteCount[RobotPins::RADAR_SERVO];
    fakeSerialInput="SERVO STATUS\n";
    advance(400);
    assert(fakePwmWriteCount[RobotPins::RADAR_SERVO] == bootWrites);
    assert(matrix.currentSymbol() == ROBOT_ROLE);
    frame(IR_CODE_UP, 500); // Boot in standby.
    assert(!moving());
    held(IR_CODE_UP, 600);
    assert(!moving());

    const uint32_t ids[] = {IR_CODE_1, IR_CODE_2, IR_CODE_3, IR_CODE_4};
    frame(IR_CODE_STAR, 700);
    frame(ids[ROBOT_ID - 1], 900);
    assert(selectedByRemote && !broadcastMode);
    assert(!showcase.isActive()); // ID is never an action.

    // Camera-like undecodable/repeat traffic must not extend a held arrow.
    frame(IR_CODE_UP, 1000);
    assert(moving());
    held(IR_CODE_UP, 1100, UNKNOWN);
    held(IR_CODE_UP, 1210); // Repeats stay disarmed after noise.
    advance(1321);
    assert(!moving());

    // Real NEC holds and NEC2 full frames still refresh the watchdog.
    frame(IR_CODE_DOWN, 2000);
    for (uint32_t t = 2110; t <= 2440; t += 110) held(IR_CODE_DOWN, t);
    assert(moving());
    frame(IR_CODE_DOWN, 2550, IRDATA_FLAGS_IS_REPEAT, NEC2);
    advance(2871);
    assert(!moving());
    held(IR_CODE_DOWN, 2890);
    assert(!moving()); // A late repeat cannot restart movement.

    frame(IR_CODE_UP, 3000);
    frame(IR_CODE_OK, 3050, IRDATA_FLAGS_IS_REPEAT, NEC2);
    assert(!moving()); // A different full key with repeat flag is still OK.

    // Wrong protocols, corrupt frames, malformed lengths, and unknown keys.
    frame(IR_CODE_UP, 3200, 0, SONY);
    frame(IR_CODE_UP, 3300, IRDATA_FLAGS_PARITY_FAILED);
    frame(IR_CODE_UP, 3400, IRDATA_FLAGS_WAS_OVERFLOW);
    frame(IR_CODE_UP, 3500, 0, NEC, 30);
    frame(0x12345678, 3600);
    held(IR_CODE_UP, 3700);
    assert(!moving());

    // A held show key must not restart it, and shows never persist frames.
    frame(IR_CODE_8, 4000);
    assert(matrix.currentSymbol() == Symbol::O && fakeStoredSymbol == 1);
    const unsigned writes = fakeNvsWrites;
    uint32_t now = 5000;
    const uint32_t scenes[] = {IR_CODE_1, IR_CODE_2, IR_CODE_3,
                              IR_CODE_4, IR_CODE_5, IR_CODE_6};
    for (uint8_t scene = 1; scene <= 6; ++scene) {
        frame(scenes[scene - 1], now);
        assert(showcase.isActive());
        assert(moving() == (scene <= 3));
        const uint32_t duration = showcase.durationMs();
        held(scenes[scene - 1], now + 110);
        // Exercise every frame, all motor steps, notes, and completion.
        for (uint32_t t = now + 160; t < now + duration; t += 80) {
            advance(t);
            if (scene == 4 || scene == 5) assert(!moving());
            if (scene == 6) {
                const uint32_t elapsed = t - now;
                const bool left = elapsed >= 560 && elapsed < 800;
                const bool right = elapsed >= 1360 && elapsed < 1600;
                assert(moving() == (left || right));
                if (left || right) {
                    assert(fakeDirection[RobotPins::LEFT_DIR] == left);
                    assert(fakeDirection[RobotPins::RIGHT_DIR] == right);
                }
            }
        }
        advance(now + duration);
        assert(!showcase.isActive() && !routines.isActive() && !moving());
        assert(fakeTone == 0);
        assert(matrix.currentSymbol() == Symbol::O && fakeNvsWrites == writes);
        assertIdentityFrame(Symbol::O);
        now += duration + 500;
    }

    // All saved manual symbols and original heart orientation survive shows.
    const uint32_t symbols[] = {IR_CODE_7, IR_CODE_8, IR_CODE_9, IR_CODE_0};
    for (uint8_t s = 0; s < 4; ++s) {
        frame(symbols[s], now);
        advance(now + 110); advance(now + 220); advance(now + 330);
        assert(matrix.currentSymbol() == static_cast<Symbol>(s));
        assertIdentityFrame(static_cast<Symbol>(s));
        frame(IR_CODE_4, now + 400);
        frame(IR_CODE_OK, now + 500);
        assertIdentityFrame(static_cast<Symbol>(s));
        assert(!showcase.isActive() && !moving() && fakeTone == 0);
        now += 1000;
    }
    assert(std::memcmp(fakeMatrix, MatrixFrames::HEART_FULL, 8) == 0);

    // OK cuts a factory pivot and prevents the remaining choreography.
    frame(IR_CODE_6, now);
    advance(now + 480);
    advance(now + 560);
    assert(moving());
    frame(IR_CODE_OK, now + 600);
    assert(!moving() && !showcase.isActive() && fakeTone == 0);
    advance(now + 1360);
    assert(!moving());
    now += 2000;

    // A delayed iteration skips missed turns instead of replaying them.
    frame(IR_CODE_6, now);
    advance(now + 1700);
    assert(!moving() && showcase.isActive());
    frame(IR_CODE_OK, now + 1800);
    now += 2000;

    // Arrows, symbol keys, selection, and a new scene interrupt immediately.
    frame(IR_CODE_6, now);
    advance(now + 480);
    advance(now + 560);
    assert(moving());
    frame(IR_CODE_LEFT, now + 600);
    assert(!showcase.isActive() && manualMotionActive && !moving() && fakeTone == 0);
    advance(now + 660);
    assert(moving());
    frame(IR_CODE_1, now + 700);
    frame(IR_CODE_7, now + 800);
    assert(!showcase.isActive() && !moving() && matrix.currentSymbol() == Symbol::I);
    frame(IR_CODE_2, now + 900);
    frame(IR_CODE_5, now + 1000);
    assert(showcase.isActive() && !moving());
    frame(IR_CODE_STAR, now + 1100);
    assert(!moving() && !showcase.isActive() && selectionPending);
    frame(IR_CODE_OK, now + 1200);
    assert(!selectionPending && fakeTone == 0);

    // Selecting a different unit ignores commands; broadcast enables shows.
    frame(IR_CODE_STAR, now + 1400);
    frame(ids[ROBOT_ID % 4], now + 1600);
    frame(IR_CODE_1, now + 1800);
    assert(!showcase.isActive() && !moving());
    frame(IR_CODE_HASH, now + 2000);
    frame(IR_CODE_4, now + 2200);
    assert(broadcastMode && showcase.isActive() && !moving());
    frame(IR_CODE_OK, now + 2400);

    // Every interruption route must request a smooth return to the front.
    const uint32_t interrupts[] = {IR_CODE_OK, IR_CODE_UP, IR_CODE_7,
                                  IR_CODE_4, IR_CODE_STAR, IR_CODE_HASH};
    now += 3000;
    for (uint32_t key : interrupts) {
        frame(IR_CODE_HASH, now);
        frame(IR_CODE_5, now + 100);
        for (uint32_t t = now + 120; t <= now + 2100; t += 20) advance(t);
        assert(head.commandedRelativeDegrees() <= 1 - head.limitDegrees());
        assert(!moving());
        frame(key, now + 2120);
        for (uint32_t t = now + 2140; t <= now + 3500; t += 20) advance(t);
        assert(head.commandedRelativeDegrees() == 0);
        frame(IR_CODE_OK, now + 3520);
        now += 4500;
    }
    frame(IR_CODE_HASH, now);

    // A broadcast factory show moves only this robot's head in its assigned slot.
    const uint32_t groupStart = now + 100;
    frame(IR_CODE_6, groupStart);
    const uint32_t waveMs = (ROBOT_ID - 1) * 480;
    for (uint32_t t = 20; t < 2880; t += 20) {
        advance(groupStart + t);
        assert(!moving());
        if (t < waveMs) assert(head.commandedRelativeDegrees() == 0 && fakeTone == 0);
        if (t == waveMs + 400) {
            const int commanded=head.commandedRelativeDegrees();
            const int progress=commanded * (ROBOT_ID % 2 == 1 ? -1 : 1);
            const int steps=400 / RadarServoTuning::STEP_MS;
            assert(progress >= steps-1 && progress <= steps+1);
        }
    }
    assert(head.commandedRelativeDegrees() == 0);
    const uint32_t finale = groupStart + ShowcaseTuning::LAB_FINALE_TICK * 80;
    advance(finale + waveMs);
    assert(fakeTone > 0);
    advance(finale + waveMs + 160);
    assertIdentityFrame(ROBOT_ROLE);
    advance(groupStart + showcase.durationMs());
    assert(!moving() && !showcase.isActive() && fakeTone == 0);
    assertIdentityFrame(Symbol::I);
    now = finale + 4000;

    // Full arrow frames keep one ramp running; held frames refresh its lease.
    now += 3000;
    frame(IR_CODE_LEFT, now);
    assert(!moving() && manualMotionActive);
    frame(IR_CODE_LEFT, now + 60); // Deliberately no IR repeat flag.
    assert(moving());
    advance(now + 160);
    const uint32_t leftBefore = fakeDuty[RobotPins::LEFT_PWM];
    const uint32_t rightBefore = fakeDuty[RobotPins::RIGHT_PWM];
    held(IR_CODE_LEFT, now + 170);
    assert(fakeDuty[RobotPins::LEFT_PWM] == leftBefore);
    assert(fakeDuty[RobotPins::RIGHT_PWM] == rightBefore);
    advance(now + 240);
    assert(fakeDuty[RobotPins::LEFT_PWM] == 255 - MotorTuning::MANUAL_TURN_PWM);
    assert(fakeDuty[RobotPins::RIGHT_PWM] == MotorTuning::MANUAL_TURN_PWM);
    advance(now + 491); // Release timeout cancels the ramp as well as PWM.
    assert(!moving());
    advance(now + 1000);
    assert(!moving());
    frame(IR_CODE_RIGHT, now + 1100);
    frame(IR_CODE_OK, now + 2120); // Cancel before ramp begins.
    advance(now + 1500);
    assert(!moving());

    // Watchdog, repeat freshness, shows, and selection across millis rollover.
    frame(IR_CODE_UP, UINT32_MAX - 100);
    held(IR_CODE_UP, 9);
    advance(330);
    assert(!moving());
    frame(IR_CODE_4, UINT32_MAX - 100);
    advance(UINT32_MAX - 100 + showcase.durationMs());
    assert(!showcase.isActive());
    frame(IR_CODE_STAR, UINT32_MAX - 100);
    advance(1400);
    assert(!selectionPending);

    // Exercise the USB entry point and persistence used for physical calibration.
    fakeSerialInput="SERVO CENTER 1700\n";
    advance(2000);
    for(uint32_t t=2040;t<=6000;t+=40)advance(t);
    assert(head.centerPulseUs()==1700 && head.atCenter());
    fakeSerialInput="SERVO SAVE\n";
    advance(6040);
    assert(head.isCalibrated());
    fakeSerialInput="SERVO CENTER 2501\n";
    advance(6080);
    assert(head.centerPulseUs()==1700);
    fakeSerialInput="SERVO OFF\n";
    advance(6120);
    assert(!head.outputEnabled() && !moving());
    std::cout << "Firmware scenarios passed for ROBOT_ID=" << ROBOT_ID << '\n';
}
