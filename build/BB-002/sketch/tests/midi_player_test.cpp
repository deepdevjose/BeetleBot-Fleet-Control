#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/midi_player_test.cpp"
#include <cassert>
#include <iostream>
#include "../src/MidiPlayer.h"
int main(){
    LightingController lights;lights.begin();MidiPlayer player(lights);
    const uint8_t notes[]={1,184,0,100,0,0,0,100,3,112,0,100}; // A4, rest, A5.
    player.begin(3);assert(!player.play(1000));assert(!player.append(1,1,notes));
    assert(player.append(0,3,notes));assert(player.received()==3);assert(player.append(0,3,notes));
    auto bad=notes[0];(void)bad;const uint8_t altered[]={1,185,0,100};assert(!player.append(0,1,altered));
    assert(player.play(1000)&&fakeTone==440);player.update(1099);assert(fakeTone==440);
    player.update(1100);assert(fakeTone==0);player.update(1200);assert(fakeTone==880);
    player.update(1300);assert(!player.playing()&&fakeTone==0);
    assert(player.play(0xfffffff0));player.update(uint32_t(0xfffffff0+100));assert(fakeTone==0);
    player.update(uint32_t(0xfffffff0+200));assert(fakeTone==880);player.stop();assert(!player.playing()&&fakeTone==0);
    assert(player.play(1000));player.update(10000);assert(!player.playing()&&fakeTone==0);
    player.begin(4096);const uint8_t longNote[]={1,184,39,16};
    for(unsigned i=0;i<30;++i)assert(player.append(i,1,longNote));
    assert(!player.append(30,1,longNote)&&player.received()==30); // Five minute RAM limit.
    std::cout<<"MIDI player: local timing, rests, chunk replay, bounds, cancellation and rollover passed\n";
}
