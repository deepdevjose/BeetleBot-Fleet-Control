#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/RobotSensors.h"
#pragma once
#include <Arduino.h>
#include "../RobotConfig.h"
#include "fleet/RobotFeatures.h"

// Interrupt timestamps capture short echoes even during a bounded I2C update.
// No pulseIn(), busy-wait for echo, task sleeps or unbounded sensor calls.
class RobotSensors {
public:
    void begin(){
        pinMode(RobotPins::SONAR_TRIG,OUTPUT);digitalWrite(RobotPins::SONAR_TRIG,LOW);
        for(int pin:{RobotPins::SONAR_ECHO,RobotPins::LINE_LEFT,RobotPins::LINE_RIGHT,RobotPins::LIGHT_LEFT,RobotPins::LIGHT_RIGHT})pinMode(pin,INPUT);
        analogReadResolution(12);
        attachInterruptArg(digitalPinToInterrupt(RobotPins::SONAR_ECHO),echoEdge,this,CHANGE);
    }
    void update(uint32_t now,int headAngle,bool headStable=true){
        if(!data_.ready||uint32_t(now-data_.sampledAt)>=20){
            data_.lineLeft=digitalRead(RobotPins::LINE_LEFT)==AutonomousTuning::LINE_ACTIVE_LEVEL;data_.lineRight=digitalRead(RobotPins::LINE_RIGHT)==AutonomousTuning::LINE_ACTIVE_LEVEL;
            data_.lightLeft=analogRead(RobotPins::LIGHT_LEFT);data_.lightRight=analogRead(RobotPins::LIGHT_RIGHT);
            data_.sampledAt=now;data_.ready=true;
        }
        data_.headSettled=headStable;
        if(!headStable||pingAngle_!=headAngle){
            noInterrupts();armed_=false;rose_=false;echoReady_=false;interrupts();
            data_.distanceValid=false;data_.cm=0;
            if(!headStable)return;
        }
        bool completed=false;uint32_t width=0,capturedAt=0;
        noInterrupts();if(echoReady_){width=echoWidth_;capturedAt=echoAtMs_;completed=true;echoReady_=false;}interrupts();
        if(completed){
            ++echoCount_;lastWidthUs_=width;
            const unsigned cm=(width+29)/58;data_.distanceValid=cm>=2&&cm<=400;data_.cm=data_.distanceValid?cm:0;
            data_.distanceAt=capturedAt;data_.angle=pingAngle_;
        }
        if(armed_&&uint32_t(micros()-pingUs_)>=25000){armed_=false;++timeoutCount_;data_.distanceValid=false;data_.cm=0;}
        // The ISR may run just after the loop cached `now`. A future timestamp
        // is unusable until the next loop, but must not invalidate a new echo.
        if(data_.distanceValid&&int32_t(now-data_.distanceAt)>=250){data_.distanceValid=false;data_.cm=0;}
        // The installed 2020 module requires at least 200 ms between triggers.
        if(!started_||uint32_t(now-lastPing_)>=220){
            started_=true;++pingCount_;lastPing_=now;pingAngle_=headAngle;
            noInterrupts();armed_=false;rose_=false;echoReady_=false;interrupts();
            digitalWrite(RobotPins::SONAR_TRIG,LOW);delayMicroseconds(2);
            pingUs_=micros();armed_=true;digitalWrite(RobotPins::SONAR_TRIG,HIGH);delayMicroseconds(15);digitalWrite(RobotPins::SONAR_TRIG,LOW);
        }
    }
    const bfcs::SensorSnapshot& snapshot()const{return data_;}
    uint32_t pingCount()const{return pingCount_;}
    uint32_t echoCount()const{return echoCount_;}
    uint32_t timeoutCount()const{return timeoutCount_;}
    uint32_t lastWidthUs()const{return lastWidthUs_;}
private:
    bfcs::SensorSnapshot data_;
    volatile bool armed_=false,rose_=false,echoReady_=false;
    volatile uint32_t riseUs_=0,echoWidth_=0,echoAtMs_=0;
    uint32_t pingUs_=0,lastPing_=0;int8_t pingAngle_=0;bool started_=false;
    uint32_t pingCount_=0,echoCount_=0,timeoutCount_=0,lastWidthUs_=0;
    static void ARDUINO_ISR_ATTR echoEdge(void* context){
        auto& self=*static_cast<RobotSensors*>(context);if(!self.armed_)return;
        if(digitalRead(RobotPins::SONAR_ECHO)){self.riseUs_=micros();self.rose_=true;}
        else if(self.rose_){self.echoWidth_=uint32_t(micros()-self.riseUs_);self.echoAtMs_=millis();self.armed_=false;self.echoReady_=true;}
    }
};
