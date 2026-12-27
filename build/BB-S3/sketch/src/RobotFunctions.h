#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/RobotFunctions.h"
#pragma once
#include "MotorController.h"
#include "LightingController.h"
#include "MatrixController.h"
#include "RadarServoController.h"
#include "fleet/FleetCore.h"
#include "MidiPlayer.h"
#include "SoundPlayer.h"

class RobotFunctions {
public:
    RobotFunctions(MotorController& m,LightingController& l,MatrixController& x,RadarServoController& h):motors_(m),lights_(l),matrix_(x),head_(h),midi_(l),sounds_(l){}
    const MidiPlayer& midi()const{return midi_;}
    bool start(bfcs::AutoMode mode,uint8_t speed,uint16_t threshold,uint32_t now){
        if(!bfcs::supportedMode(mode)||speed<20||speed>bfcs::MaxSpeed||threshold>4095)return false;
        motors_.stop();
        mode_=mode;speed_=speed;threshold_=threshold;lightL_=lightR_=false;head_.center();
        lineDirection_=0;lineSeen_=false;stepAt_=now-20;
        return true;
    }
    void stopMode(){mode_=bfcs::AutoMode::Manual;motors_.stop();head_.center();}
    void cancel(uint32_t now){stopMode();rgbProgram_=0;sounds_.stop();midi_.stop();lights_.silence();matrix_.endShowcase(now);}
    bool active()const{return mode_!=bfcs::AutoMode::Manual;}
    bfcs::AutoMode mode()const{return mode_;}
    const char* phaseName()const{return active()?"RUNNING":"IDLE";}
    uint8_t modeMask()const{return 9;}
    uint16_t effectMask()const{
        uint16_t mask=bfcs::AllEffects;
        if(!head_.isReady())mask&=~(1u<<unsigned(bfcs::Effect::Servo));
        if(!lights_.buzzerReady())for(auto effect:{bfcs::Effect::Beep,bfcs::Effect::Melody,bfcs::Effect::Sound,bfcs::Effect::MidiBegin,bfcs::Effect::MidiChunk,bfcs::Effect::MidiPlay})mask&=~(1u<<unsigned(effect));
        return mask;
    }
    void effect(const bfcs::Command& c,uint32_t now){
        using E=bfcs::Effect;
        switch(c.effect){
            case E::Color:rgbProgram_=0;color(c.value);break;
            case E::Off:rgbProgram_=0;lights_.setColor(0,0,0);break;
            case E::Rainbow:rgbProgram_=1;rgbAt_=now-80;break;
            case E::Chase:rgbProgram_=2;rgbColor_=c.value;rgbAt_=now-80;break;
            case E::Blink:rgbProgram_=3;rgbColor_=c.value;rgbAt_=now-250;break;
            case E::Beep:midi_.stop();sounds_.stop();lights_.silence();lights_.beep(c.value,c.duration,now);break;
            case E::Melody:midi_.stop();sounds_.play(c.value==1?11:10,now);break;
            case E::MidiBegin:sounds_.stop();midi_.begin(c.value);break;
            case E::MidiChunk:midi_.append(c.value,c.duration,c.notes);break;
            case E::MidiPlay:sounds_.stop();midi_.play(now);break;
            case E::Animation:rgbProgram_=4+uint8_t(uint32_t(c.value)>>24);rgbColor_=c.value&0xffffff;rgbPhase_=0;rgbAt_=now-80;break;
            case E::Sound:midi_.stop();sounds_.play(c.value,now);break;
            case E::Symbol:matrix_.setSymbol(static_cast<Symbol>(c.value),false,now);break;
            case E::Matrix:matrix_.showTemporaryFrame(c.pixels);break;
            case E::Brightness:matrix_.setBrightness(c.value);break;
            case E::Servo:
                if(active()){stopMode();motors_.stop();}
                head_.setRelativeDegrees(c.value);break;
        }
    }
    void update(uint32_t now,const bfcs::SensorSnapshot& s){
        midi_.update(now);sounds_.update(now);
        if(rgbProgram_&&uint32_t(now-rgbAt_)>=(rgbProgram_==3?250u:80u)){
            rgbAt_=now;++rgbPhase_;
            if(rgbProgram_==1){const uint8_t p=rgbPhase_;if(p<85)lights_.setColor(p*3,255-p*3,0);else if(p<170)lights_.setColor(255-(p-85)*3,0,(p-85)*3);else lights_.setColor(0,(p-170)*3,255-(p-170)*3);}
            if(rgbProgram_==2)lights_.showChase(rgbPhase_,rgbColor_>>16,(rgbColor_>>8)&255,rgbColor_&255);
            if(rgbProgram_==3)color((rgbPhase_&1)?rgbColor_:0);
            if(rgbProgram_>=5)lights_.animate(rgbProgram_-4,rgbPhase_,rgbColor_);
        }
        if(!active()||uint32_t(now-stepAt_)<20)return;
        stepAt_=now;
        if(!s.ready||uint32_t(now-s.sampledAt)>150){
            motors_.stop();lineSeen_=false;lineDirection_=0;
            return;
        }
        const int turn=speed_<90?speed_:90;
        if(mode_==bfcs::AutoMode::Line){
            updateLine(now,s);
        }else if(mode_==bfcs::AutoMode::Light){
            lightL_=above(s.lightLeft,lightL_);lightR_=above(s.lightRight,lightR_);
            if(lightL_&&lightR_)drive(speed_,speed_);else if(lightL_)drive(-turn,turn);else if(lightR_)drive(turn,-turn);else motors_.stop();
        }
    }
private:
    MotorController& motors_;LightingController& lights_;MatrixController& matrix_;RadarServoController& head_;
    MidiPlayer midi_;
    SoundPlayer sounds_;
    bfcs::AutoMode mode_=bfcs::AutoMode::Manual;
    uint8_t speed_=100,rgbProgram_=0,rgbPhase_=0;uint16_t threshold_=3000;
    uint32_t stepAt_=0,rgbAt_=0,rgbColor_=0;
    bool lightL_=false,lightR_=false;
    int8_t lineDirection_=0;
    bool lineSeen_=false;
    uint32_t lineAt_=0;
    void updateLine(uint32_t now,const bfcs::SensorSnapshot& s) {
        const int turn=speed_<AutonomousTuning::LINE_TURN_PWM?speed_:AutonomousTuning::LINE_TURN_PWM;
        if(s.lineLeft||s.lineRight) {
            lineSeen_=true;lineAt_=now;
            if(s.lineLeft&&s.lineRight){lineDirection_=0;drive(speed_,speed_);return;}
            lineDirection_=s.lineLeft?-1:1;
        } else if(!lineSeen_||!lineDirection_||uint32_t(now-lineAt_)>=AutonomousTuning::LINE_RECOVERY_MS) {
            motors_.stop();return;
        }
        // Correct with a stopped inner wheel instead of reversing it. If both
        // sensors lose the line, briefly continue the last observed correction.
        if(lineDirection_<0)drive(0,turn);else drive(turn,0);
    }
    void drive(int l,int r){motors_.networkDifferential(l,r);}
    void color(uint32_t c){lights_.setColor(c>>16,(c>>8)&255,c&255);}
    bool above(unsigned value,bool was)const{return was?value+80>=threshold_:value>unsigned(threshold_)+80;}
};
