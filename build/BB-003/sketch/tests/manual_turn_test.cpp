#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/manual_turn_test.cpp"
#include <cassert>
#include <iostream>
#include "../src/MotorController.h"

static uint32_t effort(uint8_t directionPin, uint8_t pwmPin) {
    return fakeDirection[directionPin] == HIGH ? 255 - fakeDuty[pwmPin] : fakeDuty[pwmPin];
}

static void assertStopped() {
    assert(effort(RobotPins::LEFT_DIR, RobotPins::LEFT_PWM) == 0);
    assert(effort(RobotPins::RIGHT_DIR, RobotPins::RIGHT_PWM) == 0);
}

static void assertBalancedTurn(uint32_t expected, bool left) {
    assert(effort(RobotPins::LEFT_DIR, RobotPins::LEFT_PWM) == expected);
    assert(effort(RobotPins::RIGHT_DIR, RobotPins::RIGHT_PWM) == expected);
    assert(fakeDirection[RobotPins::LEFT_DIR] == (left ? HIGH : LOW));
    assert(fakeDirection[RobotPins::RIGHT_DIR] == (left ? LOW : HIGH));
}

int main() {
    MotorController motors;
    assert(motors.begin());
    motors.turnLeftSmooth(100);
    assertStopped();
    motors.update(139);
    assertStopped();
    motors.update(140);
    assertStopped();
    for (uint32_t now = 160; now <= 340; now += 20) {
        motors.update(now);
        assertBalancedTurn(MotorTuning::MANUAL_TURN_PWM * (now - 140) / 200, true);
    }
    motors.update(1000);
    assertBalancedTurn(MotorTuning::MANUAL_TURN_PWM, true);

    // Opposite arrow starts from a pause, without instant power reversal.
    motors.turnRightSmooth(1100);
    assertStopped();
    motors.update(1139);
    assertStopped();
    motors.update(1160);
    assertBalancedTurn(9, false);
    motors.update(1340);
    assertBalancedTurn(90, false);

    // OK/release cancels the pending ramp; no later update can restart it.
    motors.stop();
    motors.update(2000);
    assertStopped();
    motors.turnLeftSmooth(2100);
    motors.stop();
    motors.update(3000);
    assertStopped();

    // Existing straight drive and timed-show pivots retain their raw outputs.
    motors.turnLeftSmooth(3100);
    motors.update(3160);
    motors.forward();
    motors.update(4000);
    assert(fakeDirection[RobotPins::LEFT_DIR] == LOW);
    assert(fakeDirection[RobotPins::RIGHT_DIR] == LOW);
    assert(fakeDuty[RobotPins::LEFT_PWM] == 150 && fakeDuty[RobotPins::RIGHT_PWM] == 150);
    motors.reverse();
    motors.update(4500);
    assert(fakeDirection[RobotPins::LEFT_DIR] == HIGH);
    assert(fakeDirection[RobotPins::RIGHT_DIR] == HIGH);
    assert(fakeDuty[RobotPins::LEFT_PWM] == 150 && fakeDuty[RobotPins::RIGHT_PWM] == 150);
    motors.turnLeft();
    assert(fakeDuty[RobotPins::LEFT_PWM] == 150 && fakeDuty[RobotPins::RIGHT_PWM] == 150);
    motors.turnRight();
    assert(fakeDuty[RobotPins::LEFT_PWM] == 150 && fakeDuty[RobotPins::RIGHT_PWM] == 150);

    motors.turnRightSmooth(5000);
    fakeNextPwmWriteFails = true;
    motors.update(5060);
    assertStopped();
    motors.update(5300);
    assertStopped();

    motors.turnLeftSmooth(UINT32_MAX - 99);
    motors.update(UINT32_MAX - 39); // 60 ms after start.
    assertBalancedTurn(9, true);
    motors.update(140); // 240 ms after start, through rollover.
    assertBalancedTurn(90, true);
    motors.stop();
    std::cout << "Manual turns: ramp, balanced effort, stop, direction changes, PWM failure and rollover passed\n";
}
