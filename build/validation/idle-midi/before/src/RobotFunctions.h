#pragma once
#include "MotorController.h"
#include "LightingController.h"
#include "MatrixController.h"
#include "RadarServoController.h"
#include "fleet/FleetCore.h"

class RobotFunctions {
public:
    RobotFunctions(MotorController& m,LightingController& l,MatrixController& x,RadarServoController& h):motors_(m),lights_(l),matrix_(x),head_(h){}
    bool start(bfcs::AutoMode mode,uint8_t speed,uint16_t threshold,uint32_t now){
        if(unsigned(mode)<1||unsigned(mode)>4||speed<20||speed>bfcs::MaxSpeed||threshold>4095)return false;
        if((mode==bfcs::AutoMode::Avoid||mode==bfcs::AutoMode::Follow)&&!head_.isReady())return false;
        if(mode==bfcs::AutoMode::Avoid&&head_.limitDegrees()==0)return false;
        motors_.stop();mode_=mode;speed_=speed;threshold_=threshold;phase_=0;phaseAt_=now;settled_=false;left_=right_=-1;lightL_=lightR_=false;head_.center();
        if(mode==bfcs::AutoMode::Avoid||mode==bfcs::AutoMode::Follow)head_.setRelativeDegrees(0);
        return true;
    }
    void stopMode(){mode_=bfcs::AutoMode::Manual;phase_=0;settled_=false;}
    void cancel(uint32_t now){stopMode();rgbProgram_=0;melody_=-1;lights_.silence();matrix_.endShowcase(now);}
    bool active()const{return mode_!=bfcs::AutoMode::Manual;}
    bfcs::AutoMode mode()const{return mode_;}
    uint8_t modeMask()const{return head_.isReady()?(head_.limitDegrees()>0?15:13):9;}
    uint16_t effectMask()const{return bfcs::AllEffects&~(head_.isReady()?0:(1u<<unsigned(bfcs::Effect::Servo)));}
    void effect(const bfcs::Command& c,uint32_t now){
        using E=bfcs::Effect;
        switch(c.effect){
            case E::Color:rgbProgram_=0;color(c.value);break;
            case E::Off:rgbProgram_=0;lights_.setColor(0,0,0);break;
            case E::Rainbow:rgbProgram_=1;rgbAt_=now-80;break;
            case E::Chase:rgbProgram_=2;rgbColor_=c.value;rgbAt_=now-80;break;
            case E::Blink:rgbProgram_=3;rgbColor_=c.value;rgbAt_=now-250;break;
            case E::Beep:melody_=-1;lights_.silence();lights_.beep(c.value,c.duration,now);break;
            case E::Melody:melody_=0;noteAt_=now-200;break;
            case E::Symbol:matrix_.setSymbol(static_cast<Symbol>(c.value),false,now);break;
            case E::Matrix:matrix_.showTemporaryFrame(c.pixels);break;
            case E::Brightness:matrix_.setBrightness(c.value);break;
            case E::Servo:
                if(active()){stopMode();motors_.stop();}
                head_.setRelativeDegrees(c.value);break;
        }
    }
    void update(uint32_t now,const bfcs::SensorSnapshot& s){
        if(rgbProgram_&&uint32_t(now-rgbAt_)>=(rgbProgram_==3?250u:80u)){
            rgbAt_=now;++rgbPhase_;
            if(rgbProgram_==1){const uint8_t p=rgbPhase_;if(p<85)lights_.setColor(p*3,255-p*3,0);else if(p<170)lights_.setColor(255-(p-85)*3,0,(p-85)*3);else lights_.setColor(0,(p-170)*3,255-(p-170)*3);}
            if(rgbProgram_==2)lights_.showChase(rgbPhase_,rgbColor_>>16,(rgbColor_>>8)&255,rgbColor_&255);
            if(rgbProgram_==3)color((rgbPhase_&1)?rgbColor_:0);
        }
        if(melody_>=0&&uint32_t(now-noteAt_)>=200){
            static const uint16_t notes[]={262,294,330,349,392,440,494};
            noteAt_=now;if(melody_<7)lights_.beep(notes[melody_++],180,now);else{melody_=-1;lights_.silence();}
        }
        if(!active()||uint32_t(now-stepAt_)<20)return;
        stepAt_=now;
        if(!s.ready||uint32_t(now-s.sampledAt)>150){motors_.stop();return;}
        const int turn=speed_<90?speed_:90;
        if(mode_==bfcs::AutoMode::Line){
            if(s.lineLeft&&s.lineRight)drive(speed_,speed_);
            else if(s.lineLeft)drive(-turn,turn);else if(s.lineRight)drive(turn,-turn);else motors_.stop();
        }else if(mode_==bfcs::AutoMode::Light){
            lightL_=above(s.lightLeft,lightL_);lightR_=above(s.lightRight,lightR_);
            if(lightL_&&lightR_)drive(speed_,speed_);else if(lightL_)drive(-turn,turn);else if(lightR_)drive(turn,-turn);else motors_.stop();
        }else if(mode_==bfcs::AutoMode::Follow){
            head_.center();if(!head_.positionSettled(now)||head_.commandedRelativeDegrees()!=0||!s.freshDistance(now,0)){motors_.stop();return;}
            if(s.cm<8){const int back=speed_<60?speed_:60;drive(-back,-back);}
            else if(s.cm>=13&&s.cm<35)drive(speed_,speed_);else motors_.stop();
        }else avoid(now,s,turn);
    }
private:
    MotorController& motors_;LightingController& lights_;MatrixController& matrix_;RadarServoController& head_;
    bfcs::AutoMode mode_=bfcs::AutoMode::Manual;
    uint8_t speed_=100,phase_=0,rgbProgram_=0,rgbPhase_=0;uint16_t threshold_=3000;
    uint32_t stepAt_=0,phaseAt_=0,settleAt_=0,rgbAt_=0,rgbColor_=0,noteAt_=0;
    bool settled_=false,lightL_=false,lightR_=false;int left_=-1,right_=-1,melody_=-1;
    void drive(int l,int r){motors_.networkDifferential(l,r);}
    void color(uint32_t c){lights_.setColor(c>>16,(c>>8)&255,c&255);}
    bool above(unsigned value,bool was)const{return was?value+80>=threshold_:value>unsigned(threshold_)+80;}
    void phase(uint8_t p,uint32_t now){phase_=p;phaseAt_=now;settled_=false;motors_.stop();}
    bool at(int angle,uint32_t now,const bfcs::SensorSnapshot& s){
        head_.setRelativeDegrees(angle);
        if(!head_.positionSettled(now)||head_.commandedRelativeDegrees()!=angle){settled_=false;return false;}
        if(!settled_){settled_=true;settleAt_=now;}
        return uint32_t(now-settleAt_)>=120&&s.freshDistance(now,angle)&&int32_t(s.distanceAt-settleAt_)>=80;
    }
    void avoid(uint32_t now,const bfcs::SensorSnapshot& s,int turn){
        if(phase_==0){
            head_.center();
            if(!at(0,now,s)){motors_.stop();return;}
            if(s.cm>20)drive(speed_<100?speed_:100,speed_<100?speed_:100);
            else {left_=right_=-1;phase(1,now);head_.setRelativeDegrees(-head_.limitDegrees());}
        }else if(phase_==1){
            motors_.stop();if(at(-head_.limitDegrees(),now,s)){left_=s.cm;phase(2,now);}else if(uint32_t(now-phaseAt_)>3000)phase(5,now);
        }else if(phase_==2){
            motors_.stop();if(at(head_.limitDegrees(),now,s)){right_=s.cm;phase(3,now);}else if(uint32_t(now-phaseAt_)>4000)phase(5,now);
        }else if(phase_==3){
            motors_.stop();if(at(0,now,s)){if(left_>20||right_>20)phase(4,now);else phase(5,now);}
            else if(uint32_t(now-phaseAt_)>3000)phase(5,now);
        }else if(phase_==4){
            if(uint32_t(now-phaseAt_)>=200){phase(0,now);return;}
            if(left_>right_)drive(-turn,turn);else drive(turn,-turn);
        }else {motors_.stop();head_.center();if(uint32_t(now-phaseAt_)>=500)phase(0,now);}
    }
};
