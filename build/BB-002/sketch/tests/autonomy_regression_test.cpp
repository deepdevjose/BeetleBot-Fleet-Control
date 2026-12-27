#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/autonomy_regression_test.cpp"
#include <cassert>
#include <iostream>
#include "../src/RobotSensors.h"
#include "../src/RobotFunctions.h"

static int left(){return fakeDirection[33]?int(fakeDuty[26])-255:int(fakeDuty[26]);}
static int right(){return fakeDirection[32]?int(fakeDuty[25])-255:int(fakeDuty[25]);}
static bool moving(){return left()||right();}

int main(){
    // An interrupt captured before a long loop pause must retain its real age.
    RobotSensors sensors;fakeNow=0;fakeMicroExtra=0;sensors.begin();sensors.update(0,0);
    fakeNow=1;fakeInput[18]=HIGH;fakeIsr[18](fakeIsrContext[18]);
    fakeNow=6;fakeInput[18]=LOW;fakeIsr[18](fakeIsrContext[18]);
    fakeNow=400;sensors.update(400,0);
    assert(!sensors.snapshot().distanceValid);
    // Even a completed echo belongs only to the orientation that triggered it.
    fakeNow=620;sensors.update(620,0);
    fakeNow=621;fakeInput[18]=HIGH;fakeIsr[18](fakeIsrContext[18]);
    fakeNow=626;fakeInput[18]=LOW;fakeIsr[18](fakeIsrContext[18]);
    fakeNow=630;sensors.update(630,20,true);
    assert(!sensors.snapshot().distanceValid);

    MotorController motors;LightingController lights;MatrixController matrix;RadarServoController head;
    fakeNow=1000;assert(motors.begin());lights.begin();matrix.begin(Symbol::I);assert(head.begin(fakeNow));
    RobotFunctions functions(motors,lights,matrix,head);
    bfcs::SensorSnapshot s;s.ready=true;uint32_t now=fakeNow;
    auto tick=[&](int frontCm=0,int leftCm=0,int rightCm=0){
        now+=20;fakeNow=now;head.update(now);s.sampledAt=now;
        s.headSettled=head.positionSettled(now);
        if(!s.headSettled)s.distanceValid=false;
        if(s.headSettled&&uint32_t(now-s.distanceAt)>=220){
            s.angle=head.commandedRelativeDegrees();
            s.cm=s.angle<0?leftCm:s.angle>0?rightCm:frontCm;
            s.distanceValid=s.cm>=2&&s.cm<=400;s.distanceAt=now;
        }
        functions.update(now,s);
    };
    assert(functions.start(bfcs::AutoMode::Line,100,3000,now));
    tick();assert(!moving()); // No search direction until a line has been seen.
    s.lineLeft=s.lineRight=true;tick();assert(left()==100&&right()==100);
    s.lineRight=false;tick();
    assert(left()==0&&right()>0&&right()<=100); // An arc, not counter-rotation.
    s.lineLeft=false;tick();assert(left()==0&&right()>0);
    for(int i=0;i<20;++i)tick();
    assert(!moving()); // Recovery is bounded.
    s.lineRight=true;tick();assert(left()>0&&right()==0);
    functions.stopMode();assert(!moving());

    assert(!functions.start(bfcs::AutoMode::Follow,100,3000,now));
    assert(!functions.start(bfcs::AutoMode::Avoid,100,3000,now));
    bfcs::AutoMode parsed;
    assert(!bfcs::modeFrom("AVOID",parsed)&&!bfcs::modeFrom("FOLLOW",parsed));
    assert(bfcs::modeFrom("LINE",parsed)&&bfcs::modeFrom("LIGHT",parsed));
    bfcs::MotorWatchdog gate;bfcs::Command c;c.action=bfcs::Action::Mode;c.sequence=1;c.deadline=now+250;
    for(auto retired:{bfcs::AutoMode::Avoid,bfcs::AutoMode::Follow}){
        c.mode=retired;assert(gate.accept(c,now)==bfcs::MotorWatchdog::Result::Rejected);
    }
    std::cout<<"Autonomy regressions: echo age/orientation, line arcs/recovery and retired-mode rejection passed ID="<<ROBOT_ID<<"\n";
}
