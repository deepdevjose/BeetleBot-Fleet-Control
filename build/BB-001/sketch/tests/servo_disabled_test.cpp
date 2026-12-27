#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/servo_disabled_test.cpp"
#include <cassert>
#include <iostream>
#include "../BeetleBot_IoT_Fleet.ino"

static void command(uint32_t raw, uint32_t now) {
    fakeNow = now;
    handleIRCommand(raw, now);
    loop();
}

int main() {
    static_assert(!RadarServoTuning::OUTPUT_ENABLED);
    setup();
    assert(!head.isReady() && !head.outputEnabled());
    for (const char* input : {"SERVO CENTER 1500\n", "SERVO PULSE 499\n",
                              "SERVO POS 30\n", "SERVO TEST\n", "SERVO SAVE\n"}) {
        fakeSerialInput = input;
        fakeNow += 3000;
        loop();
    }
    command(IR_CODE_STAR, 20000);
    command(IR_CODE_4, 20100);
    command(IR_CODE_5, 20200);
    for (uint32_t t = 20300; t < 34000; t += 100) { fakeNow = t; loop(); }
    command(IR_CODE_HASH, 35000);
    command(IR_CODE_6, 35100);
    for (uint32_t t = 35200; t < 70000; t += 100) { fakeNow = t; loop(); }
    assert(!head.outputEnabled());
    assert(fakePwmAttachCount[RobotPins::RADAR_SERVO] == 0);
    assert(fakePwmWriteCount[RobotPins::RADAR_SERVO] == 0);
    // The replacement servo must be adjustable through explicit USB pulses,
    // including below the old physical robot's lower bound of 1290 us.
    fakeSerialInput="SERVO PULSE 1500\n";fakeNow=71000;loop();
    assert(head.outputEnabled()&&head.calibrationOnly()&&!head.isReady()&&!head.isCalibrated());
    assert(head.currentPulseUs()==1500);
    fakeSerialInput="SERVO PULSE 1000\n";fakeNow=71100;loop();
    for(uint32_t t=71140;t<74000;t+=40){fakeNow=t;loop();}
    assert(head.currentPulseUs()==1000);
    const auto writes=fakePwmWriteCount[RobotPins::RADAR_SERVO];
    for(const char* input:{"SERVO POS 30\n","SERVO CENTER 1600\n","SERVO DIR -1\n","SERVO SAVE\n","SERVO TEST\n"}){
        fakeSerialInput=input;fakeNow+=100;loop();
    }
    assert(head.currentPulseUs()==1000&&!head.isCalibrated());
    assert(fakePwmWriteCount[RobotPins::RADAR_SERVO]==writes);
    command(IR_CODE_5,76000);
    for(uint32_t t=76100;t<89000;t+=100){fakeNow=t;loop();}
    assert(head.currentPulseUs()==1000&&fakePwmWriteCount[RobotPins::RADAR_SERVO]==writes);
    assert(!head.probePulseUs(2501)&&head.currentPulseUs()==1000);
    fakeSerialInput="SERVO OFF\n";fakeNow+=100;loop();assert(!head.outputEnabled());
    head.setRelativeDegrees(30);head.center();assert(!head.outputEnabled());
    fakeSerialInput="SERVO PULSE 1000\n";fakeNow+=100;loop();
    assert(head.outputEnabled()&&head.currentPulseUs()==1000); // No forced re-centering.
    std::cout << "Disabled automatic servo: boot/routines stay off, explicit USB calibration works, angle commands and saving unmeasured bounds are blocked.\n";
}
