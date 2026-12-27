#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/demo_trial_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>
#include "../src/fleet/DemoCoordinator.h"
using namespace bfcs;

struct TrialSent {int robot;Command command;uint32_t at;};
struct TrialFixture {
    FleetCore core;
    std::vector<TrialSent> sent;
    bool online[4]={},ackStops=true,ackEffects=true,failEffects=false;
    MotorWatchdog gates[4];
    DemoCoordinator demo;
    int admin,visitor;
    TrialFixture(int chosen,uint32_t now=0):demo(core,send,this) {
        admin=core.newSession(0,"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",now);
        visitor=core.newSession(1,"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",now);
        for(int s:{admin,visitor}){core.sessions[s].fd=10+s;core.sessions[s].connection=1;}
        for(int r=0;r<4;++r){
            auto& bot=core.robots[r];online[r]=chosen<0||r==chosen;
            bot.registered=bot.confirmed=online[r];bot.stopPending=!online[r];
            bot.demo=bot.differential=true;bot.demoVersion=2;bot.effects=AllEffects;
            strcpy(bot.boot,"0123456789abcdef");strcpy(bot.epoch,"fedcba9876543210");strcpy(bot.mac,"00:11:22:33:44:00");bot.mac[16]=char('0'+r);
        }
        alive(now);
    }
    void alive(uint32_t now) {
        for(auto& session:core.sessions)session.lastHeartbeat=now;
        for(int r=0;r<4;++r){
            if(online[r])core.robots[r].lastSeen=now;
            if(gates[r].expired(now)){++core.robots[r].watchdogStops;gates[r].stop();}
        }
    }
    void tick(uint32_t now){alive(now);demo.tick(now);}
    void complete(uint32_t now,uint32_t limit=200000){
        for(uint32_t t=20;t<limit&&demo.active();t+=20)tick(now+t);
        assert(!demo.active()&&!core.demoActive);
    }
    void isolated(int chosen)const {
        for(const auto& s:sent){assert(s.robot==chosen);assert(s.command.ttl==250);}
        for(int r=0;r<4;++r)if(r!=chosen){assert(core.robots[r].txSequence==0&&!gates[r].active());}
    }
    static bool send(void* context,int r,const Command& command,uint32_t now,bool) {
        auto& f=*static_cast<TrialFixture*>(context);f.sent.push_back({r,command,now});
        if(f.failEffects&&command.action!=Action::Stop)return false;
        auto& bot=f.core.robots[r];++bot.txSequence;
        if(command.action==Action::Stop?f.ackStops:f.ackEffects)bot.ackSequence=bot.txSequence;
        Command delivered=command;delivered.sequence=bot.txSequence;delivered.deadline=now+delivered.ttl;
        assert(f.gates[r].accept(delivered,now)==MotorWatchdog::Result::Accepted);
        if(command.action==Action::Stop&&f.ackStops)bot.stopPending=false;
        return true;
    }
};
static DemoConfig measuredFor(unsigned r) {
    DemoConfig c;c.motion=c.measured=true;
    c.leftMs[r]=1100+r*100;c.rightMs[r]=1200+r*100;
    c.left45Ms[r]=600+r*30;c.right45Ms[r]=650+r*30;
    c.reverseMs[r]=700+r*60;c.forwardMs[r]=750+r*60;
    return c;
}
static DemoTestPlan trial(const DemoConfig& c,unsigned r,DemoTestStep step) {
    DemoTestPlan p;p.choreography.config=c;p.robot=r;p.step=step;return p;
}
static void sameFrame(const DemoFrame& actual,const DemoFrame& expected) {
    assert(actual.phase==expected.phase&&actual.local==expected.local);
    assert(actual.left==expected.left&&actual.right==expected.right);
    assert(actual.color==expected.color&&actual.brightness==expected.brightness);
    assert(actual.hz==expected.hz&&actual.noteKey==expected.noteKey);
    assert(!memcmp(actual.pixels,expected.pixels,8));
}
static void exactSourceFrames(unsigned r) {
    const auto c=measuredFor(r);auto p=trial(c,r,DemoTestStep::Sequence);const auto& source=p.choreography;
    const bool left=r%2==0;
    const uint32_t cycle=2u*(left?c.left45Ms[r]:c.right45Ms[r])+(left?c.rightMs[r]:c.leftMs[r])+400;
    const DemoPhase stages[]={DemoPhase::Countdown,DemoPhase::Reverse,DemoPhase::Partners,DemoPhase::PartnerHello,
        DemoPhase::Front,DemoPhase::AudienceHello,DemoPhase::Solos,DemoPhase::Home,DemoPhase::Relay,DemoPhase::Finale};
    const uint32_t lengths[]={3000,uint32_t(c.reverseMs[r])+400,uint32_t(c.rightMs[r])+400,2*cycle+400,
        uint32_t(c.rightMs[r])+400,2*cycle+400,source.soloLength(r),uint32_t(c.forwardMs[r])+400,1400,10000};
    uint32_t offset=0;
    for(unsigned i=0;i<10;++i){
        for(uint32_t local:{0u,1u,lengths[i]/2,lengths[i]-1}){
            uint32_t at=source.phaseStart(stages[i])+local;
            if(stages[i]==DemoPhase::Solos)at=source.soloStart(r)+local;
            if(stages[i]==DemoPhase::Relay)at+=r*1400;
            sameFrame(p.frame(r,offset+local),source.frame(r,at));
            for(unsigned other=0;other<4;++other)if(other!=r){const auto f=p.frame(other,offset+local);assert(!f.left&&!f.right&&!f.hz);}
        }
        offset+=lengths[i];
    }
    assert(offset==p.duration());
    const auto done=p.frame(r,offset);assert(done.phase==DemoPhase::Done&&!done.left&&!done.right);
    p.step=DemoTestStep::Solo;
    for(uint32_t local:{0u,249u,250u,source.soloLength(r)-1})sameFrame(p.frame(r,1000+local),source.frame(r,source.soloStart(r)+local));
    assert(p.duration()==1000+source.soloLength(r));
    const DemoPhase individual[]={DemoPhase::Reverse,DemoPhase::Partners,DemoPhase::PartnerHello,DemoPhase::Front,DemoPhase::AudienceHello,DemoPhase::Solos,DemoPhase::Home};
    for(unsigned i=0;i<7;++i){
        p.step=DemoTestStep(i);const uint32_t at=individual[i]==DemoPhase::Solos?source.soloStart(r):source.phaseStart(individual[i]);
        for(uint32_t local:{0u,251u,p.duration()-1001})sameFrame(p.frame(r,1000+local),source.frame(r,at+local));
    }
    p.step=DemoTestStep::Animations;p.choreography.config.motion=false;
    const auto& visual=p.choreography;
    for(uint32_t local:{0u,499u,5999u})sameFrame(p.frame(r,1000+local),visual.frame(r,visual.soloStart(r)+local));
    for(uint32_t local:{0u,199u,1399u})sameFrame(p.frame(r,7000+local),visual.frame(r,visual.phaseStart(DemoPhase::Relay)+r*1400+local));
    for(uint32_t local:{0u,999u,9999u})sameFrame(p.frame(r,8400+local),visual.frame(r,visual.phaseStart(DemoPhase::Finale)+local));
    assert(p.duration()==18400);
}
int main() {
    const DemoTestStep steps[]={DemoTestStep::Reverse,DemoTestStep::Partners,DemoTestStep::PartnerHello,DemoTestStep::Front,
        DemoTestStep::AudienceHello,DemoTestStep::Solo,DemoTestStep::Home,DemoTestStep::Animations,DemoTestStep::Sequence,
        DemoTestStep::Left45,DemoTestStep::Right45,DemoTestStep::Left90,DemoTestStep::Right90};
    for(auto step:steps){DemoTestStep parsed{};assert(demoTestStepFrom(demoTestStepName(step),parsed)&&parsed==step);}
    DemoTestStep unchanged=DemoTestStep::Home;
    const char* invalidNames[]={nullptr,"","reverse","LEFT_46","SEQUENCE ","-1"};
    for(const char* bad:invalidNames){assert(!demoTestStepFrom(bad,unchanged));assert(unchanged==DemoTestStep::Home);}
    assert(!*demoTestStepName(DemoTestStep(255)));
    for(unsigned r=0;r<4;++r){
        auto c=measuredFor(r);assert(c.validFor(r)&&!c.valid()&&!c.validFor(-1)&&!c.validFor(4));
        uint16_t* fields[]={&c.leftMs[r],&c.rightMs[r],&c.left45Ms[r],&c.right45Ms[r],&c.reverseMs[r],&c.forwardMs[r]};
        for(auto field:fields){const auto saved=*field;for(uint16_t bad:{0,99,6001}){*field=bad;assert(!c.validFor(r));}*field=saved;}
        exactSourceFrames(r);
        const auto angles=trial(c,r,DemoTestStep::Left45);
        for(auto step:{DemoTestStep::Left45,DemoTestStep::Right45,DemoTestStep::Left90,DemoTestStep::Right90}){
            auto p=angles;p.step=step;
            const uint32_t expected=step==DemoTestStep::Left45?c.left45Ms[r]:step==DemoTestStep::Right45?c.right45Ms[r]:step==DemoTestStep::Left90?c.leftMs[r]:c.rightMs[r];
            const bool left=step==DemoTestStep::Left45||step==DemoTestStep::Left90;
            unsigned moving=0;
            for(uint32_t t=0;t<p.duration();++t){const auto f=p.frame(r,t);if(f.left){++moving;assert(f.left==(left?-90:90)&&f.right==-f.left);}}
            assert(moving==expected&&p.duration()==1000+expected+400);
        }
        // Each test succeeds with only the chosen robot registered/online.
        for(auto step:steps){
            TrialFixture f(r);assert(!strcmp(f.demo.startTest(f.admin,c,r,step,0),"OK"));
            assert(f.demo.test()&&f.demo.testRobot()==int(r)&&!strcmp(f.demo.testStep(),demoTestStepName(step)));
            assert(f.core.demoActive&&f.sent.size()==1&&f.sent[0].command.action==Action::Stop&&f.sent[0].command.demoArm);
            assert(!strcmp(f.core.claim(f.visitor,(r+1)%4,0),"DEMO_ACTIVE"));
            assert(!strcmp(f.demo.start(f.admin,DemoConfig{},0),"DEMO_ACTIVE"));
            f.tick(0);f.complete(0);assert(!strcmp(f.demo.reason(),"DEMO_COMPLETE"));f.isolated(r);
            bool moving=false,neutral=false;
            for(const auto& s:f.sent)if(s.command.action==Action::Drive){
                if(s.command.left||s.command.right)moving=true;else neutral=true;
            }
            if(step==DemoTestStep::Animations){assert(!f.demo.motion()&&!moving&&!neutral);}
            else assert(moving&&neutral); // neutral transition precedes completion STOP.
            assert(!f.gates[r].active()&&f.core.robots[r].watchdogStops==0);
        }
        // Changes and faults from an unselected/offline unit cannot abort this test.
        TrialFixture unrelated(r);assert(!strcmp(unrelated.demo.startTest(unrelated.admin,c,r,DemoTestStep::Sequence,0),"OK"));unrelated.tick(0);
        auto& other=unrelated.core.robots[(r+1)%4];++other.emergencyStops;++other.watchdogStops;other.locked=true;strcpy(other.boot,"replacement-boot!");
        unrelated.complete(0);assert(!strcmp(unrelated.demo.reason(),"DEMO_COMPLETE"));unrelated.isolated(r);
    }
    {
        TrialFixture f(2);auto c=measuredFor(2);
        assert(!strcmp(f.demo.startTest(f.visitor,c,2,DemoTestStep::Solo,0),"ADMIN_REQUIRED"));
        assert(!strcmp(f.demo.startTest(f.admin,c,-1,DemoTestStep::Solo,0),"INVALID_ROBOT"));
        assert(!strcmp(f.demo.startTest(f.admin,c,2,DemoTestStep(255),0),"INVALID_COMMAND"));
        c.left45Ms[2]=0;assert(!strcmp(f.demo.startTest(f.admin,c,2,DemoTestStep::Solo,0),"DEMO_CALIBRATION_REQUIRED"));
        c=measuredFor(2);c.measured=false;assert(!strcmp(f.demo.startTest(f.admin,c,2,DemoTestStep::Solo,0),"DEMO_CALIBRATION_REQUIRED"));
        c=measuredFor(2);f.core.robots[2].demoVersion=1;
        assert(!strcmp(f.demo.startTest(f.admin,c,2,DemoTestStep::Solo,0),"DEMO_UPDATE_REQUIRED"));
        assert(!strcmp(f.demo.startTest(f.admin,c,2,DemoTestStep::Animations,0),"OK"));f.tick(0);f.complete(0);
        for(const auto& s:f.sent)assert(s.command.action!=Action::Drive);
    }
    for(int kind=0;kind<4;++kind){
        TrialFixture f(-1);auto& other=f.core.robots[3];other.owner=f.visitor;
        if(kind==0)strcpy(other.movement,"FORWARD");
        if(kind==1)other.mode=AutoMode::Line;
        if(kind==2)other.routine=1;
        if(kind==3)other.midiPlaying=true;
        assert(!strcmp(f.demo.startTest(f.admin,measuredFor(0),0,DemoTestStep::Sequence,0),"DEMO_ROBOTS_BUSY"));assert(f.sent.empty()&&!f.core.demoActive);
    }
    {
        TrialFixture f(-1);f.core.robots[3].owner=f.visitor;
        assert(!strcmp(f.demo.startTest(f.admin,measuredFor(0),0,DemoTestStep::Solo,0),"OK"));f.tick(0);f.complete(0);f.isolated(0);
    }
    // Selected faults stop only the selected robot and preserve the global lease
    // through STOP acknowledgement and bounded cleanup.
    const char* reasons[]={"DEMO_IR_STOP","DEMO_WATCHDOG_STOP","DEMO_ROBOT_DISCONNECTED","DEMO_ROBOT_DISCONNECTED",
        "DEMO_ROBOT_DISCONNECTED","DEMO_ADMIN_DISCONNECTED","DEMO_ADMIN_DISCONNECTED","DEMO_STOPPED","DEMO_ROUTING_FAILED","DEMO_TIMING_FAULT","DEMO_ROBOT_DISCONNECTED","DEMO_STOPPED"};
    for(unsigned fault=0;fault<12;++fault){
        TrialFixture f(1);assert(!strcmp(f.demo.startTest(f.admin,measuredFor(1),1,DemoTestStep::Sequence,0),"OK"));f.tick(0);
        for(uint32_t t=20;t<=3100;t+=20)f.tick(t);
        auto& bot=f.core.robots[1];uint32_t now=3120;
        if(fault==0)++bot.emergencyStops;
        if(fault==1)++bot.watchdogStops;
        if(fault==2)strcpy(bot.boot,"replacement-boot!");
        if(fault==3)strcpy(bot.mac,"11:22:33:44:55:66");
        if(fault==4)bot.confirmed=false;
        if(fault==5)f.core.sessions[f.admin].fd=-1;
        if(fault==6)++f.core.sessions[f.admin].connection;
        if(fault==7)bot.stopPending=true;
        if(fault==8){f.failEffects=true;now=3180;} // A due DRIVE refresh exercises send failure.
        if(fault==9)now=3280;
        if(fault==10){now=3500;f.online[1]=false;}
        if(fault==11)f.demo.stop(now);
        const auto before=f.sent.size();f.alive(now);f.demo.tick(now);
        if(strcmp(f.demo.reason(),reasons[fault]))std::cerr<<"fault "<<fault<<": expected "<<reasons[fault]<<", got "<<f.demo.reason()<<"\n";
        assert(f.demo.active()&&f.core.demoActive&&!strcmp(f.demo.reason(),reasons[fault]));
        bool stop=fault==11;
        for(size_t i=before;i<f.sent.size();++i)if(f.sent[i].command.action==Action::Stop)stop=true;
        assert(stop);f.complete(now,4000);f.isolated(1);assert(!f.gates[1].active());
    }
    {
        TrialFixture f(3);f.ackStops=false;
        assert(!strcmp(f.demo.startTest(f.admin,measuredFor(3),3,DemoTestStep::Left90,0),"OK"));
        f.complete(0,4000);assert(!strcmp(f.demo.reason(),"DEMO_ARM_TIMEOUT"));f.isolated(3);
        for(const auto& s:f.sent)assert(s.command.action==Action::Stop);
    }
    {
        TrialFixture f(0);assert(!strcmp(f.demo.startTest(f.admin,measuredFor(0),0,DemoTestStep::Left90,0),"OK"));f.tick(0);f.tick(20);
        f.ackEffects=false;f.demo.stop(40);f.complete(40,4000);
        assert(!strcmp(f.demo.reason(),"DEMO_CLEANUP_FAILED"));f.isolated(0);
    }
    for(bool pending:{false,true})for(bool mac:{false,true}){
        TrialFixture f(2);assert(!strcmp(f.demo.startTest(f.admin,measuredFor(2),2,DemoTestStep::Sequence,0),"OK"));f.tick(0);f.tick(20);
        f.demo.stop(40,"DEMO_IR_STOP");
        if(pending){f.ackEffects=false;f.tick(60);} // Symbol is now awaiting its original robot's ACK.
        auto& bot=f.core.robots[2];
        if(mac)strcpy(bot.mac,"aa:bb:cc:dd:ee:ff");else strcpy(bot.boot,"replacement-boot!");
        bot.ackSequence=bot.txSequence; // A new identity cannot confirm old effects.
        const auto before=f.sent.size();f.tick(80);assert(f.demo.active());f.complete(80,4000);
        assert(!strcmp(f.demo.reason(),"DEMO_IR_STOP"));f.isolated(2);
        for(size_t i=before;i<f.sent.size();++i)assert(f.sent[i].command.action==Action::Stop);
    }
    for(unsigned phase=0;phase<4;++phase){
        TrialFixture f(0);assert(!strcmp(f.demo.startTest(f.admin,measuredFor(0),0,DemoTestStep::Reverse,0),"OK"));
        uint32_t now=0;
        if(phase>0){f.tick(0);for(now=20;now<=1020;now+=20)f.tick(now);}
        if(phase>1){f.demo.stop(now,"DEMO_COMPLETE");if(phase==3){f.ackEffects=false;f.tick(now+20);}now+=40;}
        strcpy(f.core.robots[0].epoch,"new-registration");
        f.core.robots[0].stopPending=false; // A new registration's STOP already ACKed.
        f.core.robots[0].ackSequence=f.core.robots[0].txSequence;
        const auto before=f.sent.size();f.tick(now);
        assert(f.demo.active()&&!strcmp(f.demo.reason(),"DEMO_ROBOT_DISCONNECTED"));
        f.complete(now,4000);f.isolated(0);
        for(size_t i=before;i<f.sent.size();++i)assert(f.sent[i].command.action==Action::Stop);
    }
    // Unsigned clock rollover does not change a selected timing or reservation.
    {
        constexpr uint32_t start=0xfffffc00u;TrialFixture f(3,start);
        assert(!strcmp(f.demo.startTest(f.admin,measuredFor(3),3,DemoTestStep::Right45,start),"OK"));f.tick(start);f.complete(start);
        assert(!strcmp(f.demo.reason(),"DEMO_COMPLETE"));f.isolated(3);
    }
    std::cout<<"Single-robot Demo: exact choreography frames, own solo, measured 45/90 timings, all selections isolated, offline peers, capability/lease guards, neutral cut-offs and bounded fault cleanup passed.\n";
}
