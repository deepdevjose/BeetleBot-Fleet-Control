#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/motion_console_test.cpp"
#include <cassert>
#include <iostream>
#define BFCS_ENABLE_WIFI 1
#include "../BeetleBot_IoT_Fleet.ino"
static bool moving(){return fakeDuty[RobotPins::LEFT_PWM]||fakeDuty[RobotPins::RIGHT_PWM];}
int main(){
    setup();fakeNow=3000;loop();
    servoConsoleCommand("MOTION STATUS",3000);assert(!motionCalibration.active()&&!moving());
    servoConsoleCommand("MOTION RUN 1 -90 90 1000",3100);assert(motionCalibration.active()&&moving());
    handleIRCommand(IR_CODE_UP,3110);assert(motionCalibration.active());
    handleIRCommand(IR_CODE_OK,3120);assert(!motionCalibration.active()&&!moving());assert(!strcmp(motionCalibration.result(),"IR_STOP"));
    servoConsoleCommand("MOTION RUN 1 -90 90 1000",3200);assert(!moving());
    servoConsoleCommand("MOTION RUN 2 80 80 1000",3300);assert(moving());
    bfcs::Command remote;remote.action=bfcs::Action::Drive;remote.left=160;remote.right=160;
    applyFleetCommand(remote,3310);assert(!motionCalibration.active()&&!moving());
    servoConsoleCommand("MOTION RUN 3 80 80 1000 trailing",3400);assert(!moving());
    for(const char* bad:{"MOTION RUN 4 -90 90 -4294966296","MOTION RUN 4294967297 -90 90 1000","MOTION RUN 4 -4294967386 90 1000","MOTION RUN -1 -90 90 1000"}){
        servoConsoleCommand(bad,3500);assert(!moving()&&!motionCalibration.active());
    }
    std::cout<<"Motion console: read-only connection, IR stop, replay, remote override and malformed RUN passed.\n";
}
