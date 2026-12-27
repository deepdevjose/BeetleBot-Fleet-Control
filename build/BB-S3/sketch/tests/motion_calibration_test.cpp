#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/motion_calibration_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include "../src/MotionCalibration.h"
static bool moving(){return fakeDuty[RobotPins::LEFT_PWM]||fakeDuty[RobotPins::RIGHT_PWM];}
int main(){
    MotorController motors;assert(motors.begin());MotionCalibration trial(motors);
    assert(!trial.active()&&!moving());
    for(uint32_t start:{0u,0xffffff00u}){
        MotionCalibration run(motors);
        assert(!strcmp(run.start(1,-90,90,1000,start),"OK"));
        assert(moving()&&fakeDirection[RobotPins::LEFT_DIR]==HIGH&&fakeDuty[RobotPins::LEFT_PWM]==165);
        for(unsigned ms=100;ms<1000;ms+=100){run.ping(1,start+ms);run.tick(start+ms);assert(run.active());}
        run.tick(start+1000);assert(!run.active()&&!moving()&&!strcmp(run.result(),"DONE"));assert(run.elapsed(start+1200)==1000);
        assert(!strcmp(run.start(1,-90,90,1000,start+1200),"REPLAYED_TRIAL"));
        assert(!strcmp(run.start(2,80,80,2000,start+1300),"OK"));
        assert(!strcmp(run.start(2,80,80,2000,start+1400),"BUSY"));
        run.ping(99,start+1500);run.tick(start+1800);assert(!run.active()&&!moving()&&!strcmp(run.result(),"WATCHDOG"));
        assert(!strcmp(run.start(3,-80,-80,5000,start+1900),"OK"));
        run.stop(start+1950,"IR_STOP");run.ping(3,start+2000);run.tick(start+2100);
        assert(!run.active()&&!moving()&&!strcmp(run.result(),"IR_STOP"));
        assert(run.elapsed(start+2200)==50);
    }
    for(auto duration:{0u,99u,5001u,0xffffffffu})assert(strcmp(trial.start(10,90,-90,duration,0),"OK"));
    assert(strcmp(trial.start(0,90,-90,1000,0),"OK"));
    assert(strcmp(trial.start(10,160,-160,1000,0),"OK"));
    assert(strcmp(trial.start(10,90,90,1000,0),"OK"));
    assert(!moving());
    std::cout<<"Motion calibration: finite local timing, exact speeds, replay, heartbeat loss, emergency STOP and rollover passed.\n";
}
