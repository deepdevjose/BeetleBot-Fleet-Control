#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/RobotFeatures.h"
#pragma once
#include <stdint.h>
#include <string.h>
namespace bfcs {
enum class AutoMode:uint8_t {Manual,Line,Avoid,Follow,Light};
// Keep retired numeric IDs reserved so existing LINE/LIGHT clients stay compatible.
inline bool supportedMode(AutoMode mode){return mode==AutoMode::Line||mode==AutoMode::Light;}
inline const char* modeName(AutoMode m){static const char* names[]={"MANUAL","LINE","AVOID","FOLLOW","LIGHT"};return names[unsigned(m)<=4?unsigned(m):0];}
inline bool modeFrom(const char* name,AutoMode& mode){for(unsigned i=1;i<=4;++i)if(supportedMode(AutoMode(i))&&name&&!strcmp(name,modeName(AutoMode(i)))){mode=AutoMode(i);return true;}return false;}
enum class Effect:uint8_t {Color,Rainbow,Chase,Blink,Off,Beep,Melody,Symbol,Matrix,Servo,Brightness,MidiBegin,MidiChunk,MidiPlay,Animation,Sound};
constexpr uint16_t AllEffects=0xffff;
constexpr uint16_t MidiMaxNotes=4096, MidiChunkNotes=16;
inline const char* effectName(Effect e){static const char* names[]={"COLOR","RAINBOW","CHASE","BLINK","OFF","BEEP","MELODY","SYMBOL","MATRIX","SERVO","BRIGHTNESS","MIDI_BEGIN","MIDI_CHUNK","MIDI_PLAY","ANIMATION","SOUND"};return names[unsigned(e)<=15?unsigned(e):0];}
inline bool effectFrom(const char* name,Effect& effect){for(unsigned i=0;i<=15;++i)if(name&&!strcmp(name,effectName(Effect(i)))){effect=Effect(i);return true;}return false;}
inline bool validEffect(Effect e,int32_t value,uint16_t duration){
    switch(e){
        case Effect::Color:case Effect::Chase:case Effect::Blink:return value>=0&&value<=0xffffff;
        case Effect::Beep:return value==0||(value>=100&&value<=3000&&duration>=40&&duration<=1000);
        case Effect::Symbol:return value>=0&&value<=3;
        case Effect::Servo:return value>=-45&&value<=45;
        case Effect::Brightness:return value>=0&&value<=15;
        case Effect::Melody:return value==0||value==1;
        case Effect::MidiBegin:return value>0&&value<=MidiMaxNotes;
        case Effect::MidiChunk:return value>=0&&value<MidiMaxNotes&&duration>0&&duration<=MidiChunkNotes&&value+duration<=MidiMaxNotes;
        case Effect::MidiPlay:case Effect::Rainbow:case Effect::Off:case Effect::Matrix:return value==0;
        case Effect::Animation:return value>=0x01000000&&value<=0x06ffffff;
        case Effect::Sound:return value>=0&&value<=9;
    }return false;
}
struct SensorSnapshot {
    uint32_t sampledAt=0,distanceAt=0;
    uint16_t cm=0,lightLeft=0,lightRight=0;
    int8_t angle=0;
    bool ready=false,distanceValid=false,lineLeft=false,lineRight=false,headSettled=true;
    bool freshDistance(uint32_t now,int atAngle)const{return ready&&headSettled&&distanceValid&&uint32_t(now-distanceAt)<250&&angle==atAngle;}
};
}
