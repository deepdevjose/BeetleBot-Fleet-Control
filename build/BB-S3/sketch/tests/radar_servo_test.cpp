#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/radar_servo_test.cpp"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "../src/RadarServoController.h"
#include "../src/RadarScan.h"

static uint32_t duty(int pulse) { return (pulse * 65535UL + 10000UL) / 20000UL; }
static void advance(RadarServoController& servo, uint32_t& now, unsigned count) {
    for (unsigned i=0; i<count; ++i) {
        now += RadarServoTuning::STEP_MS;
        const int before=servo.currentPulseUs();
        servo.update(now);
        assert(std::abs(servo.currentPulseUs()-before)<=11);
        assert(servo.currentPulseUs()>=500 && servo.currentPulseUs()<=2500);
    }
}

int main() {
    static_assert(RobotPins::RADAR_SERVO==4);
    constexpr int centers[] = {1205, 1141, 2003, 1430};
    constexpr int leftBounds[] = {1995, 1985, 2500, 1831};
    constexpr int rightBounds[] = {500, 500, 1289, 1023};
    constexpr int savedCenters[] = {1300, 1300, 1800, 1400};
    const int initialCenter=centers[ROBOT_ID-1];
    const int initialLeft=leftBounds[ROBOT_ID-1];
    const int initialRight=rightBounds[ROBOT_ID-1];
    const int scanLimit=30;
    RadarServoController passive;
    assert(!passive.begin(0,false));
    passive.center();passive.setRelativeDegrees(30);passive.update(1000);
    assert(fakePwmAttachCount[4]==0 && fakePwmWriteCount[4]==0);

    // A reset always writes the calibrated center, regardless of old PWM duty.
    fakeDuty[4]=duty(1995);
    RadarServoController startup;
    assert(startup.begin(0,true,true));
    assert(startup.outputEnabled() && !startup.isReady() && !startup.positionSettled(0));
    assert(!startup.positionSettled(UINT32_MAX));
    assert(fakeDuty[4]==duty(initialCenter));
    startup.setRelativeDegrees(30);
    startup.update(RadarServoTuning::STARTUP_CENTER_MS-1);
    assert(startup.currentPulseUs()==initialCenter && !startup.isReady());
    startup.update(RadarServoTuning::STARTUP_CENTER_MS);
    assert(startup.isReady() && startup.atCenter() && startup.positionSettled(2000));
    startup.disableOutput();

    RadarServoController servo;
    uint32_t now=3000;
    assert(servo.begin(now));
    assert(!servo.outputEnabled() && servo.centerPulseUs()==initialCenter);
    assert(servo.direction()==-1 && servo.limitDegrees()==scanLimit);
    assert(servo.leftPulseUs()==initialLeft && servo.rightPulseUs()==initialRight);
    assert(servo.isCalibrated());
    servo.setRelativeDegrees(0);
    const uint32_t centerDuty=fakeDuty[4];
    assert(centerDuty==duty(initialCenter));

    int previous=0;
    for(unsigned elapsed=20;elapsed<=8000;elapsed+=20){
        now=3000+elapsed;
        const int scanTarget=RadarScan::relativeDegrees(elapsed,scanLimit);
        servo.setRelativeDegrees(scanTarget);
        servo.update(now);
        assert(std::abs(servo.commandedRelativeDegrees()-scanTarget)<=1);
        assert(std::abs(servo.commandedRelativeDegrees()-previous)<=1);
        previous=servo.commandedRelativeDegrees();
        if(servo.currentPulseUs()!=initialCenter)assert(!servo.atCenter());
    }
    assert(fakeDuty[4]==centerDuty);
    for(int request:{-1000,1000}){
        servo.setRelativeDegrees(request);
        advance(servo,now,100);
        assert(servo.commandedRelativeDegrees()==(request<0?-scanLimit:scanLimit));
        if(ROBOT_ID==1)assert(servo.currentPulseUs()==(request<0?1538:872));
        if(ROBOT_ID==2)assert(servo.currentPulseUs()==(request<0?1474:808));
        if(ROBOT_ID==3)assert(servo.currentPulseUs()==(request<0?2336:1670));
        if(ROBOT_ID==4)assert(servo.currentPulseUs()==(request<0?1763:1097));
    }
    servo.center();advance(servo,now,100);
    assert(servo.atCenter() && servo.positionSettled(now));

    // A target change blocks readings immediately, including before a PWM step.
    servo.setRelativeDegrees(10);
    assert(!servo.positionSettled(now));
    advance(servo,now,50);
    assert(servo.positionSettled(now));
    servo.center();assert(!servo.positionSettled(now));
    advance(servo,now,50);

    assert(!servo.setCenterPulseUs(499) && !servo.setCenterPulseUs(2501));
    const int savedCenter=savedCenters[ROBOT_ID-1];
    assert(servo.setCenterPulseUs(savedCenter));advance(servo,now,100);
    assert(servo.setDirection(-1));
    assert(!servo.setDirection(0));
    assert(servo.saveCalibration());
    RadarServoController restored;
    assert(restored.begin(now));
    assert(restored.isCalibrated() && restored.centerPulseUs()==savedCenter && restored.direction()==-1);
    restored.setRelativeDegrees(-30);advance(restored,now,100);
    assert(restored.currentPulseUs()==savedCenter+333);
    restored.center();advance(restored,now,100);
    fakeServoSaveFails=true;
    assert(!restored.saveCalibration());
    RadarServoController saved;
    saved.begin(now);
    assert(saved.centerPulseUs()==savedCenter && saved.isCalibrated());
    fakeServoSaveFails=false;

    const int lowerBound=initialRight;
    const int probePulse=lowerBound+200;
    assert(restored.probePulseUs(probePulse));advance(restored,now,200);
    assert(restored.currentPulseUs()==probePulse && !restored.atCenter() && !restored.saveCalibration());
    assert(!restored.positionSettled(now)); // Raw calibration targets have no trusted heading.
    assert(!restored.probePulseUs(initialLeft+1));
    assert(!restored.probePulseUs(lowerBound-1) && !restored.probePulseUs(2501));
    assert(restored.setCenterPulseUs(lowerBound+320));advance(restored,now,100);
    assert(restored.limitDegrees()==28);
    restored.setRelativeDegrees(45);advance(restored,now,100);
    assert(restored.commandedRelativeDegrees()==28);
    restored.setRelativeDegrees(-45);advance(restored,now,150);
    assert(restored.commandedRelativeDegrees()==-28);

    // The measured profiles supersede both provisional NVS formats.
    struct Provisional { uint32_t version,revision; int32_t left,center,right; };
    const Provisional provisional{2,0,500,1600,2500};
    std::memcpy(fakeServoCalibration,&provisional,sizeof(provisional));
    fakeServoCalibrationSize=sizeof(provisional);
    RadarServoController migrated;
    migrated.begin(0);
    assert(migrated.centerPulseUs()==initialCenter);
    struct Old { uint32_t version; int32_t center,direction; } old{1,1700,1};
    std::memcpy(fakeServoCalibration,&old,sizeof(old));fakeServoCalibrationSize=sizeof(old);
    RadarServoController legacy;
    legacy.begin(0);
    assert(legacy.centerPulseUs()==initialCenter);
    assert(legacy.direction()==-1);
    if(ROBOT_ID==4){
        const Provisional previousRobot{2,1,2174,1529,1290};
        std::memcpy(fakeServoCalibration,&previousRobot,sizeof(previousRobot));
        fakeServoCalibrationSize=sizeof(previousRobot);
        RadarServoController replacement;
        replacement.begin(0);
        assert(replacement.centerPulseUs()==1430&&replacement.leftPulseUs()==1831&&replacement.rightPulseUs()==1023);
    }
    fakeServoCalibrationSize=0;
    RadarServoController rollover;
    rollover.begin(UINT32_MAX-1000,true,true);
    rollover.update(998);assert(!rollover.isReady());
    rollover.update(999);assert(rollover.positionSettled(999));

    fakeServoAttachReady=false;
    RadarServoController unavailable;
    assert(!unavailable.begin(0,true,true));
    assert(!unavailable.isReady() && !unavailable.positionSettled(5000));
    std::cout<<"Servo: measured bounds, boot centering, settling, bounded scan, NVS migration and rollover passed ID="<<ROBOT_ID<<"\n";
}
