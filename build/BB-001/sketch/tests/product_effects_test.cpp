#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/product_effects_test.cpp"
#include <cassert>
#include <iostream>
#include <set>
#include <array>
#include "../src/RobotFunctions.h"

int main(){
    LightingController lights;lights.begin();
    lights.setColor(10,20,30);const auto writes=fakeStripShows;
    for(int i=0;i<100;++i)lights.setColor(10,20,30);
    assert(fakeStripShows==writes); // Static lights must not repeatedly block the loop.
    for(int program=1;program<=6;++program){
        std::set<std::array<uint32_t,4>> frames;
        for(int phase=0;phase<24;++phase){
            lights.animate(program,phase,0x40c080);
            frames.insert({fakePixels[0],fakePixels[1],fakePixels[2],fakePixels[3]});
        }
        assert(frames.size()>1);
        assert(bfcs::validEffect(bfcs::Effect::Animation,(program<<24)|0x40c080,200));
    }
    assert(!bfcs::validEffect(bfcs::Effect::Animation,0,200));
    assert(!bfcs::validEffect(bfcs::Effect::Animation,0x07000000,200));
    SoundPlayer sounds(lights);
    for(int preset=1;preset<=11;++preset){
        sounds.play(preset,1000);assert(sounds.playing()&&fakeTone>=100&&fakeTone<=3000);
        sounds.update(10000);assert(!sounds.playing()&&fakeTone==0);
    }
    sounds.play(6,0xfffffff0u);sounds.update(uint32_t(0xfffffff0u+140));assert(fakeTone==440);
    sounds.stop();assert(fakeTone==0);
    sounds.play(0,1000);assert(!sounds.playing());
    for(int preset=0;preset<=9;++preset)assert(bfcs::validEffect(bfcs::Effect::Sound,preset,200));
    assert(!bfcs::validEffect(bfcs::Effect::Sound,10,200));

    MotorController motors;MatrixController matrix;RadarServoController head;
    motors.begin();matrix.begin(Symbol::I);head.begin(0);RobotFunctions functions(motors,lights,matrix,head);
    bfcs::SensorSnapshot s;s.ready=true;s.sampledAt=1000;s.lineLeft=s.lineRight=true;
    functions.start(bfcs::AutoMode::Line,100,3000,1000);functions.update(1000,s);
    bfcs::Command effect;effect.effect=bfcs::Effect::Sound;effect.value=5;functions.effect(effect,1000);
    assert(functions.active()&&fakeDuty[26]==100&&fakeDuty[25]==100&&fakeTone==523);
    effect.effect=bfcs::Effect::Animation;effect.value=0x015080ff;functions.effect(effect,1000);
    functions.update(1020,s);assert(functions.active()&&fakeTone==523);
    effect.effect=bfcs::Effect::Beep;effect.value=0;functions.effect(effect,1020);assert(fakeTone==0);
    effect.effect=bfcs::Effect::Sound;effect.value=8;functions.effect(effect,1040);assert(fakeTone==523);
    functions.cancel(1050);assert(!functions.active()&&fakeTone==0&&fakeDuty[26]==0&&fakeDuty[25]==0);
    std::cout<<"Product effects: six animations, cached RGB writes, nine finite sounds, overdue/rollover, drive coexistence and stop passed\n";
}
