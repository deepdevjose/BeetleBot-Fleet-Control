#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/DemoCoordinator.h"
#pragma once
#include "DemoTestPlan.h"

namespace bfcs {
// Single gateway clock, existing signed commands, no blocking delays. The robot
// watchdog still expires DRIVE locally if the gateway, browser or network fails.
class DemoCoordinator {
public:
    using Send=bool(*)(void*,int,const Command&,uint32_t,bool);
    DemoCoordinator(FleetCore& core,Send send,void* context=nullptr):core_(core),send_(send),context_(context){}
    const char* start(int session,const DemoConfig& config,uint32_t now) {
        return begin(session,config,-1,DemoTestStep::Sequence,now);
    }
    const char* startTest(int session,const DemoConfig& config,int robot,DemoTestStep step,uint32_t now) {
        if(robot<0||robot>=4)return "INVALID_ROBOT";
        if(!*demoTestStepName(step))return "INVALID_COMMAND";
        DemoConfig effective=config;if(step==DemoTestStep::Animations)effective.motion=false;
        return begin(session,effective,robot,step,now);
    }
    bool active()const{return state_!=State::Idle;}
    bool motion()const{return plan_.config.motion;}
    bool test()const{return testRobot_>=0;}
    int testRobot()const{return testRobot_;}
    const char* testStep()const{return test()?demoTestStepName(testPlan_.step):"";}
    const char* reason()const{return reason_;}
    const char* phase(uint32_t now)const {
        if(state_==State::Arming)return "Preparando robots";
        if(state_==State::Finishing)return "Deteniendo robots";
        if(state_==State::Idle)return "Lista";
        uint32_t local;return demoPhaseName(test()?testPlan_.locate(now-started_,local):plan_.locate(now-started_,local));
    }
    unsigned progress(uint32_t now)const {
        if(state_!=State::Running)return state_==State::Finishing?100:0;
        uint32_t p=(now-started_)*100/duration();return p>100?100:p;
    }
    uint32_t duration()const{return test()?testPlan_.duration():plan_.duration();}
    void stop(uint32_t now,const char* reason="DEMO_STOPPED") {
        if(!active()||state_==State::Finishing)return;
        reason_=reason;state_=State::Finishing;stateAt_=now;cleanup_=0;cleanupPending_=false;
        for(int r=0;r<4;++r) {
            if(!selected(r))continue;
            core_.robots[r].stopPending=true;
            Command stop;send_(context_,r,stop,now,true);
        }
        core_.log(now,reason);
    }
    void tick(uint32_t now) {
        if(!active())return;
        if(state_!=State::Finishing) {
            const char* fault=nullptr;
            if(!core_.live(owner_,now)||core_.sessions[owner_].connection!=connection_)fault="DEMO_ADMIN_DISCONNECTED";
            for(int r=0;r<4&&!fault;++r) {
                if(!selected(r))continue;
                const auto& robot=core_.robots[r];const auto& lane=lanes_[r];
                if(!core_.healthy(r,now)||elapsed(now,robot.lastSeen,350)||!original(r))fault="DEMO_ROBOT_DISCONNECTED";
                else if(robot.emergencyStops!=lane.estop)fault="DEMO_IR_STOP";
                else if(robot.watchdogStops!=lane.watchdog)fault="DEMO_WATCHDOG_STOP";
                else if(robot.locked||(state_==State::Running&&robot.stopPending))fault="DEMO_STOPPED";
            }
            if(fault){stop(now,fault);return;}
        }
        if(state_==State::Finishing) {finish(now);return;}
        if(state_==State::Arming) {
            bool ready=true;for(int r=0;r<4;++r)if(selected(r))ready&=core_.controllable(r,now);
            if(ready){state_=State::Running;started_=now;lastTick_=now-20;}
            else if(elapsed(now,stateAt_,1000))stop(now,"DEMO_ARM_TIMEOUT");
            return;
        }
        if(elapsed(now,lastTick_,180)){stop(now,"DEMO_TIMING_FAULT");return;}
        if(!elapsed(now,lastTick_,20))return;
        lastTick_=now;core_.activity(owner_,now);
        if(elapsed(now,started_,duration())){stop(now,"DEMO_COMPLETE");return;}
        for(int r=0;r<4;++r) {
            if(!selected(r))continue;
            const DemoFrame f=test()?testPlan_.frame(r,now-started_):plan_.frame(r,now-started_);auto& lane=lanes_[r];Command c;
            const bool moving=f.left||f.right;
            const bool wasMoving=lane.left||lane.right;
            if((moving&&(!lane.driveSent||lane.left!=f.left||lane.right!=f.right||elapsed(now,lane.driveAt,80)))||
               (!moving&&wasMoving)) {
                c.action=Action::Drive;c.left=f.left;c.right=f.right;
                lane.left=f.left;lane.right=f.right;lane.driveAt=now;lane.driveSent=true;
            } else if(f.hz&&lane.noteKey!=f.noteKey) {
                c.action=Action::Effect;c.effect=Effect::Beep;c.value=f.hz;c.duration=210;lane.noteKey=f.noteKey;
            } else if(!lane.frameSent||
                      (elapsed(now,lane.frameAt,120)&&memcmp(lane.pixels,f.pixels,8))||elapsed(now,lane.frameAt,1000)) {
                c.action=Action::Effect;c.effect=Effect::Matrix;memcpy(c.pixels,f.pixels,8);
                memcpy(lane.pixels,f.pixels,8);lane.frameAt=now;lane.frameSent=true;
            } else if(!lane.brightnessSent||
                      (elapsed(now,lane.brightnessAt,120)&&lane.brightness!=f.brightness)||elapsed(now,lane.brightnessAt,1500)) {
                c.action=Action::Effect;c.effect=Effect::Brightness;c.value=f.brightness;
                lane.brightness=f.brightness;lane.brightnessAt=now;lane.brightnessSent=true;
            } else if(lane.colorPhase!=unsigned(f.phase)) {
                c.action=Action::Effect;c.effect=Effect::Animation;
                const unsigned program=f.phase==DemoPhase::Relay?2:f.phase==DemoPhase::Finale?6:1;
                c.value=int32_t((program<<24)|f.color);lane.colorPhase=unsigned(f.phase);
            } else continue;
            if(!send_(context_,r,c,now,false)){stop(now,"DEMO_ROUTING_FAILED");return;}
        }
    }
private:
    enum class State{Idle,Arming,Running,Finishing};
    struct Lane {
        char boot[17]={},epoch[17]={},mac[18]={};uint32_t estop=0,watchdog=0,driveAt=0,frameAt=0,brightnessAt=0,noteKey=UINT32_MAX;
        int16_t left=0,right=0;unsigned colorPhase=255;
        uint8_t pixels[8]={},brightness=0;
        bool driveSent=false,frameSent=false,brightnessSent=false;
    } lanes_[4];
    FleetCore& core_;Send send_;void* context_;DemoChoreography plan_;DemoTestPlan testPlan_;
    State state_=State::Idle;int owner_=-1,testRobot_=-1;uint32_t connection_=0,stateAt_=0,started_=0,lastTick_=0;
    const char* reason_="OK";unsigned cleanup_=0;
    bool cleanupPending_=false;uint32_t cleanupAt_=0,cleanupSequences_[4]={};
    bool selected(int r)const{return testRobot_<0||r==testRobot_;}
    bool original(int r)const{return !strcmp(core_.robots[r].boot,lanes_[r].boot)&&!strcmp(core_.robots[r].epoch,lanes_[r].epoch)&&!strcmp(core_.robots[r].mac,lanes_[r].mac);}
    const char* begin(int session,const DemoConfig& config,int robotIndex,DemoTestStep step,uint32_t now) {
        if(!core_.live(session,now))return "SESSION_EXPIRED";
        if(core_.sessions[session].user!=0)return "ADMIN_REQUIRED";
        if(active()||core_.demoActive)return "DEMO_ACTIVE";
        if(robotIndex<0?!config.valid():!config.validFor(robotIndex)||(config.motion&&!config.measured))return "DEMO_CALIBRATION_REQUIRED";
        constexpr uint16_t needed=(1u<<unsigned(Effect::Matrix))|(1u<<unsigned(Effect::Brightness))|(1u<<unsigned(Effect::Beep))|(1u<<unsigned(Effect::Animation));
        for(int r=0;r<4;++r) {
            const auto& robot=core_.robots[r];
            if(robotIndex>=0&&r!=robotIndex){
                // The global Demo lease suspends ordinary control. Do not take
                // that lease away from another robot's active operation.
                if(core_.healthy(r,now)&&(strcmp(robot.movement,"STOP")||robot.mode!=AutoMode::Manual||robot.routine||robot.midiPlaying))return "DEMO_ROBOTS_BUSY";
                continue;
            }
            if(!core_.controllable(r,now)||elapsed(now,robot.lastSeen,350))return robotIndex<0?"DEMO_FOUR_ROBOTS_REQUIRED":"DEMO_ROBOT_REQUIRED";
            if(!robot.demo||!robot.differential||(robot.effects&needed)!=needed)return "DEMO_UPDATE_REQUIRED";
            if(config.motion&&robot.demoVersion<2)return "DEMO_UPDATE_REQUIRED";
            if(robot.owner>=0||robot.locked||strcmp(robot.movement,"STOP")||robot.mode!=AutoMode::Manual||robot.routine||robot.midiPlaying)return "DEMO_ROBOTS_BUSY";
        }
        plan_.config=config;testRobot_=robotIndex;testPlan_.choreography=plan_;testPlan_.robot=robotIndex<0?0:unsigned(robotIndex);testPlan_.step=step;
        owner_=session;connection_=core_.sessions[session].connection;
        state_=State::Arming;stateAt_=lastTick_=now;reason_="OK";cleanup_=0;cleanupPending_=false;
        core_.demoActive=true;++core_.ownershipRevision;
        for(int r=0;r<4;++r) {
            if(!selected(r))continue;
            auto& lane=lanes_[r];lane=Lane{};
            memcpy(lane.boot,core_.robots[r].boot,17);memcpy(lane.epoch,core_.robots[r].epoch,17);memcpy(lane.mac,core_.robots[r].mac,18);
            lane.estop=core_.robots[r].emergencyStops;lane.watchdog=core_.robots[r].watchdogStops;
            core_.robots[r].stopPending=true;
            Command stop;stop.demoArm=true;send_(context_,r,stop,now,true);
        }
        core_.log(now,test()?"Single-robot Demo test armed":config.motion?"Demo armed with calibrated motion":"Demo armed: lights and music only");
        return "OK";
    }
    void finish(uint32_t now) {
        bool same=true;for(int r=0;r<4;++r)if(selected(r))same&=original(r);
        if(!same){
            // An ID can be re-registered while a STOP or cleanup ACK is in
            // flight. A replacement must never receive the old show's effects.
            cleanupPending_=false;cleanup_=4;
            if(!strcmp(reason_,"DEMO_COMPLETE"))reason_="DEMO_ROBOT_DISCONNECTED";
            if(!elapsed(now,stateAt_,1500))return;
            state_=State::Idle;core_.demoActive=false;++core_.ownershipRevision;return;
        }
        bool ready=true;for(int r=0;r<4;++r)if(selected(r))ready&=core_.controllable(r,now);
        if(cleanupPending_) {
            bool confirmed=true;for(int r=0;r<4;++r)if(selected(r))confirmed&=!newer(cleanupSequences_[r],core_.robots[r].ackSequence);
            if(!confirmed&&!elapsed(now,cleanupAt_,350))return;
            cleanupPending_=false;
            if(!confirmed){reason_="DEMO_CLEANUP_FAILED";cleanup_=4;}
            else ++cleanup_;
        }
        if(!ready&&!elapsed(now,stateAt_,1500))return;
        if(ready&&cleanup_<4) {
            for(int r=0;r<4;++r) {
                if(!selected(r))continue;
                Command c;c.action=Action::Effect;
                if(cleanup_==0){c.effect=Effect::Symbol;c.value=r;}
                if(cleanup_==1){c.effect=Effect::Matrix;DemoChoreography::identity(r,c.pixels);}
                if(cleanup_==2){c.effect=Effect::Brightness;c.value=12;}
                if(cleanup_==3){c.effect=Effect::Animation;c.value=int32_t(0x01000000|DemoChoreography::Palette[r]);}
                if(!send_(context_,r,c,now,true)){reason_="DEMO_CLEANUP_FAILED";cleanup_=4;return;}
                cleanupSequences_[r]=core_.robots[r].txSequence;
            }
            cleanupPending_=true;cleanupAt_=now;return;
        }
        state_=State::Idle;core_.demoActive=false;++core_.ownershipRevision;
    }
};
}
