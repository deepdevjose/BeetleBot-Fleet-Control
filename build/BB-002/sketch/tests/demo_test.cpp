#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/demo_test.cpp"
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>
#include "../src/fleet/DemoCoordinator.h"
using namespace bfcs;
struct Sent {int robot;Command command;uint32_t at;};
struct Fixture {
    FleetCore core;std::vector<Sent> sent;bool fail=false,ackStops=true;
    MotorWatchdog gates[4];
    DemoCoordinator demo;int admin,visitor;
    Fixture(uint32_t now=0):demo(core,send,this) {
        admin=core.newSession(0,"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",now);
        visitor=core.newSession(1,"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",now);
        for(int s:{admin,visitor}){core.sessions[s].fd=10+s;core.sessions[s].connection=1;}
        for(auto& r:core.robots){r.registered=r.confirmed=r.demo=r.differential=true;r.demoVersion=2;r.stopPending=false;r.effects=AllEffects;strcpy(r.boot,"0123456789abcdef");}
        alive(now);
    }
    void alive(uint32_t now){
        for(auto& s:core.sessions)s.lastHeartbeat=now;
        for(int r=0;r<4;++r){
            core.robots[r].lastSeen=now;
            if(gates[r].expired(now)){++core.robots[r].watchdogStops;gates[r].stop();}
        }
    }
    void tick(uint32_t now){alive(now);demo.tick(now);}
    static bool send(void* ctx,int r,const Command& command,uint32_t now,bool) {
        auto& f=*static_cast<Fixture*>(ctx);f.sent.push_back({r,command,now});
        if(f.fail&&command.action!=Action::Stop)return false;
        auto& robot=f.core.robots[r];++robot.txSequence;robot.ackSequence=robot.txSequence;
        Command delivered=command;delivered.sequence=robot.txSequence;delivered.deadline=now+delivered.ttl;
        assert(f.gates[r].accept(delivered,now)==MotorWatchdog::Result::Accepted);
        if(command.action==Action::Stop&&f.ackStops)robot.stopPending=false;
        return true;
    }
};
static DemoConfig calibrated(){DemoConfig c;c.motion=true;for(int r=0;r<4;++r){c.leftMs[r]=500+r*50;c.rightMs[r]=600+r*50;}return c;}
int main(){
    DemoConfig visual;DemoChoreography plan;plan.config=calibrated();
    // Stage direction, two seconds in reverse, in-place greetings/solos and
    // a nominal return to the original heading/row, sampled at 1 ms.
    for(int r=0;r<4;++r){
        double heading=0;long translation=0;bool sawReverse=false,sawHome=false,sawSolo=false;
        for(uint32_t t=0;t<plan.duration();++t){
            auto f=plan.frame(r,t);assert(f.brightness>=1&&f.brightness<=14);
            if(f.left==f.right)translation+=f.left;
            else {assert(f.left==-f.right);heading+=(f.left<0?-90.0/plan.config.leftMs[r]:90.0/plan.config.rightMs[r]);}
            if(f.phase==DemoPhase::Reverse&&f.local==1999){assert(f.left==-80);sawReverse=true;}
            if(f.phase==DemoPhase::Reverse&&f.local==2000)assert(f.left==0);
            if(f.phase==DemoPhase::Partners&&f.local==0)assert((f.left<0)==(r%2==0));
            if(f.phase==DemoPhase::Front&&f.local==0)assert((f.left>0)==(r%2==0));
            if(f.phase==DemoPhase::Home&&f.local==1999){assert(f.left==80);sawHome=true;}
            if(f.phase==DemoPhase::Solos){if(f.local/6000!=unsigned(r))assert(!f.left&&!f.hz);else sawSolo=true;}
        }
        assert(sawReverse&&sawHome&&sawSolo);assert(translation==0);assert(std::abs(heading)<5.0);
        auto final=plan.frame(r,plan.duration());uint8_t glyph[8];DemoChoreography::identity(r,glyph);
        assert(final.phase==DemoPhase::Done&&!final.left&&!final.right&&!memcmp(final.pixels,glyph,8));
    }
    plan.config=visual;
    for(uint32_t t=0;t<plan.duration();t+=20)for(int r=0;r<4;++r){auto f=plan.frame(r,t);assert(!f.left&&!f.right);}
    {
        Fixture legacy;legacy.core.robots[0].demoVersion=1;
        assert(!strcmp(legacy.demo.start(legacy.admin,calibrated(),0),"DEMO_UPDATE_REQUIRED"));
        assert(!strcmp(legacy.demo.start(legacy.admin,visual,0),"OK"));
        legacy.tick(0);legacy.tick(20);
        for(const auto& sent:legacy.sent)assert(sent.command.action!=Action::Drive);
    }
    for(uint32_t start:{0u,0xffffff00u}){
        Fixture f(start);assert(!strcmp(f.demo.start(f.visitor,visual,start),"ADMIN_REQUIRED"));
        DemoConfig unknown;unknown.motion=true;assert(!strcmp(f.demo.start(f.admin,unknown,start),"DEMO_CALIBRATION_REQUIRED"));
        f.core.robots[2].demo=false;assert(!strcmp(f.demo.start(f.admin,visual,start),"DEMO_UPDATE_REQUIRED"));f.core.robots[2].demo=true;
        f.core.robots[1].owner=f.visitor;assert(!strcmp(f.demo.start(f.admin,visual,start),"DEMO_ROBOTS_BUSY"));f.core.robots[1].owner=-1;
        f.core.robots[0].confirmed=false;assert(!strcmp(f.demo.start(f.admin,visual,start),"DEMO_FOUR_ROBOTS_REQUIRED"));f.core.robots[0].confirmed=true;
        assert(!strcmp(f.demo.start(f.admin,visual,start),"OK"));
        assert(!strcmp(f.core.claim(f.visitor,0,start),"DEMO_ACTIVE"));
        assert(!strcmp(f.core.authorize(f.admin,0,start),"DEMO_ACTIVE"));
        f.tick(start); // Four fresh STOP acknowledgements precede the countdown.
        for(uint32_t t=20;t<70000&&f.demo.active();t+=20)f.tick(start+t);
        assert(!f.demo.active()&&!f.core.demoActive&&!strcmp(f.demo.reason(),"DEMO_COMPLETE"));
        for(const auto& s:f.sent){
            assert(s.command.action!=Action::Drive); // Visual mode never arms motor TTLs.
            if(s.command.action==Action::Effect&&s.command.effect==Effect::Beep)assert(s.command.value>0);
        }
        assert(f.sent.size()<3500); // Bound radio work over the complete visual show.
    }
    {
        Fixture f;assert(!strcmp(f.demo.start(f.admin,visual,0),"OK"));f.tick(0);f.tick(20);
        const uint32_t jitter[]={80,140,60,160,40,100};uint32_t now=20;unsigned step=0;
        while(now<70000&&f.demo.active()){now+=jitter[step++%6];f.tick(now);}
        assert(!f.demo.active()&&!strcmp(f.demo.reason(),"DEMO_COMPLETE"));
        for(int r=0;r<4;++r)assert(f.core.robots[r].watchdogStops==0&&!f.gates[r].active());
    }
    for(int fault=0;fault<7;++fault){
        Fixture f;auto config=calibrated();assert(!strcmp(f.demo.start(f.admin,config,0),"OK"));f.tick(0);
        for(uint32_t t=20;t<=3300;t+=20)f.tick(t);
        const auto before=f.sent.size();
        if(fault==0)++f.core.robots[2].emergencyStops;
        if(fault==1)++f.core.robots[1].watchdogStops;
        if(fault==2)strcpy(f.core.robots[0].boot,"aaaaaaaaaaaaaaaa");
        if(fault==3)f.core.robots[3].confirmed=false;
        if(fault==4)f.core.sessions[f.admin].fd=-1;
        if(fault==5)f.fail=true;
        if(fault==6){f.alive(3500);f.demo.tick(3500);}
        else f.demo.tick(3320);
        assert(f.demo.active()); // Keep reservations until STOP confirmation/timeout.
        for(uint32_t t=3520;t<5600&&f.demo.active();t+=20)f.tick(t);
        assert(!f.demo.active()&&!f.core.demoActive);
        int stops=0;for(size_t i=before;i<f.sent.size();++i){const auto& c=f.sent[i].command;if(c.action==Action::Stop)++stops;else if(c.action==Action::Drive)assert(fault==5&&i==before);}
        assert(stops>=4);
    }
    Fixture unacked;unacked.ackStops=false;assert(!strcmp(unacked.demo.start(unacked.admin,visual,0),"OK"));
    for(uint32_t t=20;t<3000;t+=20)unacked.tick(t);
    assert(!unacked.demo.active());for(const auto& s:unacked.sent)assert(s.command.action==Action::Stop);
    Fixture stale;assert(!strcmp(stale.demo.start(stale.admin,visual,0),"OK"));stale.tick(0);
    stale.core.sessions[stale.admin].lastHeartbeat=400;
    for(int r=1;r<4;++r)stale.core.robots[r].lastSeen=400;
    stale.demo.tick(400);assert(!strcmp(stale.demo.reason(),"DEMO_ROBOT_DISCONNECTED"));
    std::cout<<"Demo: directions, balanced choreography, visual-only mode, authorization, four-robot barrier, rollover, STOP/IR/watchdog/disconnect/timing faults passed.\n";
}
