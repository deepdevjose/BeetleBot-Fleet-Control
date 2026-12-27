#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/demo_measurements_test.cpp"
#include <cassert>
#include <iostream>
#include "../src/fleet/DemoChoreography.h"
using namespace bfcs;
static DemoConfig measured(){
    DemoConfig c;c.motion=c.measured=true;
    for(unsigned r=0;r<4;++r){c.leftMs[r]=800+r*50;c.rightMs[r]=900+r*50;c.left45Ms[r]=440+r*30;c.right45Ms[r]=460+r*40;c.reverseMs[r]=1000+r*100;c.forwardMs[r]=1200+r*120;}
    return c;
}
int main(){
    DemoChoreography plan;plan.config=measured();assert(plan.config.valid());
    auto incomplete=plan.config;incomplete.left45Ms[2]=0;assert(!incomplete.valid());
    incomplete=plan.config;incomplete.forwardMs[0]=0;assert(!incomplete.valid());
    incomplete=plan.config;incomplete.rightMs[1]=6001;assert(!incomplete.valid());
    incomplete=plan.config;incomplete.rightMs[1]=5001;assert(incomplete.valid()); // actual elapsed may exceed a 5000 ms request.
    for(unsigned r=0;r<4;++r){
        unsigned reverse=0,forward=0,partner=0,front=0,helloFirst=0,helloOpposite=0,soloFirst=0,soloOpposite=0;
        const bool firstLeft=r%2==0;
        for(uint32_t t=0;t<plan.duration();++t){
            auto f=plan.frame(r,t);
            if(f.phase==DemoPhase::Reverse&&f.left==-80&&f.right==-80)++reverse;
            if(f.phase==DemoPhase::Home&&f.left==80&&f.right==80)++forward;
            if(f.phase==DemoPhase::Partners&&f.left) {assert((f.left<0)==firstLeft&&f.left==-f.right);++partner;}
            if(f.phase==DemoPhase::Front&&f.left) {assert((f.left<0)!=firstLeft&&f.left==-f.right);++front;}
            if(f.phase==DemoPhase::PartnerHello&&f.left){assert(f.left==-f.right);if((f.left<0)==firstLeft)++helloFirst;else ++helloOpposite;}
            if(f.phase==DemoPhase::Solos&&f.left){assert(f.left==-f.right);if((f.left<0)==firstLeft)++soloFirst;else ++soloOpposite;}
        }
        const unsigned first45=firstLeft?plan.config.left45Ms[r]:plan.config.right45Ms[r];
        const unsigned opposite90=firstLeft?plan.config.rightMs[r]:plan.config.leftMs[r];
        assert(reverse==plan.config.reverseMs[r]&&forward==plan.config.forwardMs[r]);
        assert(partner==(firstLeft?plan.config.leftMs[r]:plan.config.rightMs[r]));
        assert(front==opposite90);
        assert(helloFirst==4*first45&&helloOpposite==2*opposite90);
        assert(soloFirst==2*(2+r)*first45&&soloOpposite==(2+r)*opposite90);
        const auto done=plan.frame(r,plan.duration());assert(done.phase==DemoPhase::Done&&!done.left&&!done.right);
    }
    // Long measurements enlarge slots. No calibrated turn is cut off merely
    // because the old six-second solo window was shorter than the motion.
    for(unsigned r=0;r<4;++r){plan.config.leftMs[r]=plan.config.rightMs[r]=6000;plan.config.left45Ms[r]=plan.config.right45Ms[r]=5000;}
    assert(plan.soloLength(3)==5*(16000+400)+600);
    assert(plan.helloWindow()==2*(16000+400)+400);
    plan.config.motion=false;
    assert(plan.duration()==61400);
    for(uint32_t t=0;t<plan.duration();t+=20)for(unsigned r=0;r<4;++r){auto f=plan.frame(r,t);assert(!f.left&&!f.right);}
    std::cout<<"Measured Demo: independent 45/90 timings, per-robot travel, MAC-ready complete profiles, full balanced cycles, long slots and visual-only mode passed.\n";
}
