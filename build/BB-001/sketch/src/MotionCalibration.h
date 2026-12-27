#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/MotionCalibration.h"
#pragma once
#include "MotorController.h"
#include <string.h>

// USB commissioning trials use the robot clock, not Wi-Fi/browser timing.
// A trial never restarts after STOP, a duplicate RUN or a missing heartbeat.
class MotionCalibration {
public:
    explicit MotionCalibration(MotorController& motors):motors_(motors){}
    static bool parseRun(const char* text,uint32_t& trial,int& left,int& right,uint32_t& duration) {
        if(strncmp(text,"MOTION RUN ",11))return false;
        const char* p=text+11;
        return unsignedToken(p,trial)&&wheelToken(p,left)&&wheelToken(p,right)&&unsignedToken(p,duration)&&end(p);
    }
    static bool parsePing(const char* text,uint32_t& trial) {
        if(strncmp(text,"MOTION PING ",12))return false;
        const char* p=text+12;return unsignedToken(p,trial)&&end(p);
    }
    const char* start(uint32_t trial,int left,int right,uint32_t duration,uint32_t now) {
        if(active_)return "BUSY";
        const bool pivot=(left==-90&&right==90)||(left==90&&right==-90);
        const bool straight=(left==80&&right==80)||(left==-80&&right==-80);
        if(!trial||(!pivot&&!straight)||duration<100||duration>5000)return "INVALID_TRIAL";
        if(haveTrial_&&int32_t(trial-trial_)<=0)return "REPLAYED_TRIAL";
        if(!motors_.isReady())return "MOTORS_UNAVAILABLE";
        trial_=trial;haveTrial_=true;left_=left;right_=right;duration_=duration;
        started_=heartbeat_=now;elapsed_=0;active_=true;result_="RUNNING";
        motors_.networkDifferential(left,right);
        return "OK";
    }
    void ping(uint32_t trial,uint32_t now){if(active_&&trial==trial_)heartbeat_=now;}
    void tick(uint32_t now){
        if(!active_)return;
        if(uint32_t(now-heartbeat_)>=500)stop(now,"WATCHDOG");
        else if(uint32_t(now-started_)>=duration_)stop(now,"DONE");
    }
    void stop(uint32_t now,const char* result="STOPPED") {
        if(!active_)return;
        elapsed_=now-started_;active_=false;result_=result;motors_.stop();
    }
    bool active()const{return active_;}
    uint32_t trial()const{return trial_;}
    uint32_t elapsed(uint32_t now)const{return active_?uint32_t(now-started_):elapsed_;}
    uint32_t duration()const{return duration_;}
    int left()const{return left_;}int right()const{return right_;}
    const char* result()const{return result_;}
private:
    static bool unsignedToken(const char*& p,uint32_t& value){
        while(*p==' ')++p;
        if(*p<'0'||*p>'9')return false;
        value=0;
        while(*p>='0'&&*p<='9'){
            const unsigned digit=unsigned(*p-'0');
            if(value>(UINT32_MAX-digit)/10)return false;
            value=value*10+digit;++p;
        }
        return !*p||*p==' ';
    }
    static bool wheelToken(const char*& p,int& value){
        while(*p==' ')++p;
        bool negative=*p=='-';if(negative)++p;
        if(*p<'0'||*p>'9')return false;
        uint32_t magnitude;if(!unsignedToken(p,magnitude)||magnitude>160)return false;
        value=negative?-int(magnitude):int(magnitude);return true;
    }
    static bool end(const char* p){while(*p==' ')++p;return !*p;}
    MotorController& motors_;bool active_=false,haveTrial_=false;
    uint32_t trial_=0,started_=0,heartbeat_=0,elapsed_=0,duration_=0;
    int left_=0,right_=0;const char* result_="IDLE";
};
