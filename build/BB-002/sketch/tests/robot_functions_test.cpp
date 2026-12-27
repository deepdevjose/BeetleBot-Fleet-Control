#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/robot_functions_test.cpp"
#include <cassert>
#include <iostream>
#include "../src/RobotSensors.h"
#include "../src/RobotFunctions.h"
static bool moving(){return fakeDuty[RobotPins::LEFT_PWM]||fakeDuty[RobotPins::RIGHT_PWM];}
int main(){
 RobotSensors sensors;sensors.begin();fakeNow=0;fakeMicroExtra=0;sensors.update(0,0);
 fakeMicroExtra+=100;fakeInput[18]=1;fakeIsr[18](fakeIsrContext[18]);fakeMicroExtra+=5800;fakeInput[18]=0;fakeIsr[18](fakeIsrContext[18]);
 fakeNow=6;sensors.update(6,0);assert(sensors.snapshot().distanceValid&&sensors.snapshot().cm==100);
 const auto afterEcho=fakeMicroExtra;fakeNow=100;sensors.update(100,0);assert(fakeMicroExtra==afterEcho); // Do not retrigger before the module's 200 ms recovery time.
 fakeNow=230;sensors.update(230,45);fakeNow=260;sensors.update(260,45);assert(!sensors.snapshot().distanceValid); // No echo must not mean clear road.
 fakeNow=500;sensors.update(500,0,true);
 fakeMicroExtra+=100;fakeInput[18]=1;fakeIsr[18](fakeIsrContext[18]);fakeMicroExtra+=5800;fakeInput[18]=0;fakeIsr[18](fakeIsrContext[18]);
 const auto beforeMotion=fakeMicroExtra;fakeNow=506;sensors.update(506,0,false);
 assert(!sensors.snapshot().distanceValid&&!sensors.snapshot().headSettled&&sensors.snapshot().ready);
 assert(fakeMicroExtra==beforeMotion); // Neither accept a pending echo nor trigger another while moving.
 fakeNow=720;sensors.update(720,0,true);assert(!sensors.snapshot().distanceValid);
 MotorController motors;LightingController lights;MatrixController matrix;RadarServoController head;
 assert(motors.begin());lights.begin();matrix.begin(Symbol::I);assert(head.begin(1000));RobotFunctions functions(motors,lights,matrix,head);
 bfcs::SensorSnapshot s;s.ready=true;uint32_t now=1000;
 auto tick=[&](unsigned cm=0,bool valid=false,bool newEcho=true){
  now+=20;fakeNow=now;s.sampledAt=now;
  s.headSettled=head.positionSettled(now);
  if(newEcho){s.distanceAt=now;s.cm=cm;s.distanceValid=valid;s.angle=head.commandedRelativeDegrees();}
  functions.update(now,s);head.update(now);
 };
 assert(functions.start(bfcs::AutoMode::Line,100,3000,now));
 s.lineLeft=s.lineRight=true;tick();assert(fakeDuty[26]==100&&fakeDuty[25]==100);
 s.lineRight=false;tick();assert(fakeDirection[33]==LOW&&fakeDuty[26]==0&&fakeDuty[25]==100);
 s.lineLeft=false;s.lineRight=true;tick();assert(fakeDirection[32]==LOW&&fakeDuty[25]==0&&fakeDuty[26]==100);
 s.lineLeft=s.lineRight=false;tick();assert(moving());
 for(int i=0;i<15;++i)tick();
 assert(!moving());
 assert(functions.start(bfcs::AutoMode::Light,100,3000,now));s.lightLeft=s.lightRight=3500;tick();assert(fakeDuty[26]==100&&fakeDuty[25]==100);
 s.lightRight=0;tick();assert(fakeDirection[33]==HIGH);s.lightLeft=2990;tick();assert(moving());s.lightLeft=2800;tick();assert(!moving());
 functions.stopMode();
 assert(functions.modeMask()==9);
 assert(!functions.start(bfcs::AutoMode::Follow,100,3000,now));
 assert(!functions.start(bfcs::AutoMode::Avoid,100,3000,now));
 assert(!functions.active()&&!moving());
 bfcs::Command effect;effect.action=bfcs::Action::Effect;effect.effect=bfcs::Effect::Beep;effect.value=440;effect.duration=200;functions.effect(effect,now);assert(fakeTone==440);lights.update(now+200);assert(fakeTone==0);
 effect.effect=bfcs::Effect::Melody;effect.value=0;functions.effect(effect,now);for(int i=0;i<90;++i)tick();assert(fakeTone==0);
 effect.effect=bfcs::Effect::Servo;effect.value=-45;functions.effect(effect,now);assert(!functions.active());for(int i=0;i<50;++i)head.update(now+40*(i+1));assert(head.commandedRelativeDegrees()==-head.limitDegrees());
 effect.effect=bfcs::Effect::Symbol;effect.value=3;functions.effect(effect,now);assert(matrix.currentSymbol()==Symbol::HEART);
 assert(!functions.start(bfcs::AutoMode::Line,161,3000,now));assert(!functions.start(bfcs::AutoMode::Light,100,4096,now));
 bfcs::MotorWatchdog gate;bfcs::Command mode;mode.action=bfcs::Action::Mode;mode.mode=bfcs::AutoMode::Line;mode.sequence=1;mode.deadline=1250;
 assert(gate.accept(mode,1000)==bfcs::MotorWatchdog::Result::Accepted);
 effect.effect=bfcs::Effect::Color;effect.value=0xabcdef;effect.sequence=2;effect.deadline=1400;
 assert(gate.accept(effect,1150)==bfcs::MotorWatchdog::Result::Accepted);assert(gate.expired(1250)); // Effects never renew motor permission.
 bfcs::Command lease=mode;lease.action=bfcs::Action::Lease;lease.sequence=3;lease.deadline=1400;
 assert(gate.accept(lease,1250)==bfcs::MotorWatchdog::Result::Rejected);
 gate.reset();mode.sequence=1;assert(gate.accept(mode,1000)==bfcs::MotorWatchdog::Result::Accepted);lease.sequence=2;assert(gate.accept(lease,1200)==bfcs::MotorWatchdog::Result::Accepted);
 bfcs::Command stop=lease;stop.action=bfcs::Action::Stop;stop.sequence=3;assert(gate.accept(stop,1201)==bfcs::MotorWatchdog::Result::Accepted);lease.sequence=4;assert(gate.accept(lease,1202)==bfcs::MotorWatchdog::Result::Rejected);
 std::cout<<"Robot functions: interrupt echo/timeout, line truth table, light hysteresis, retired object modes, sound, servo, symbols and leased autonomy passed\n";
}
