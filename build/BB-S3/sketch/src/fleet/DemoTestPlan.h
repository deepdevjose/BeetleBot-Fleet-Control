#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/DemoTestPlan.h"
#pragma once
#include "DemoChoreography.h"

namespace bfcs {
enum class DemoTestStep:uint8_t {
    Reverse,Partners,PartnerHello,Front,AudienceHello,Solo,Home,Animations,Sequence,
    Left45,Right45,Left90,Right90
};
inline const char* demoTestStepName(DemoTestStep step) {
    static const char* const names[]={"REVERSE","PARTNERS","PARTNER_HELLO","FRONT","AUDIENCE_HELLO","SOLO","HOME","ANIMATIONS","SEQUENCE","LEFT_45","RIGHT_45","LEFT_90","RIGHT_90"};
    const unsigned index=unsigned(step);return index<sizeof(names)/sizeof(names[0])?names[index]:"";
}
inline bool demoTestStepFrom(const char* name,DemoTestStep& step) {
    if(!name)return false;
    for(unsigned i=0;i<=unsigned(DemoTestStep::Right90);++i)
        if(!strcmp(name,demoTestStepName(DemoTestStep(i)))){step=DemoTestStep(i);return true;}
    return false;
}

// A view onto the existing choreography. Greetings, dances, matrix frames and
// melodies come from the same source times as the four-robot performance.
class DemoTestPlan {
public:
    DemoChoreography choreography;
    unsigned robot=0;
    DemoTestStep step=DemoTestStep::Sequence;
    uint32_t duration() const {
        uint32_t ms=countdown();for(unsigned i=0;i<stageCount();++i)ms+=stageLength(i);return ms;
    }
    DemoPhase locate(uint32_t elapsed,uint32_t& local) const {
        if(elapsed<countdown()){local=elapsed;return DemoPhase::Countdown;}
        elapsed-=countdown();
        for(unsigned i=0;i<stageCount();++i){
            const uint32_t length=stageLength(i);
            if(elapsed<length){local=elapsed;return stage(i);}
            elapsed-=length;
        }
        local=0;return DemoPhase::Done;
    }
    DemoFrame frame(unsigned r,uint32_t elapsed) const {
        if(r!=robot)return DemoFrame{};
        uint32_t local;const DemoPhase phase=locate(elapsed,local);
        if(phase==DemoPhase::Done)return choreography.frame(r,choreography.duration());
        if(phase==DemoPhase::Countdown)
            return choreography.frame(r,step==DemoTestStep::Sequence?local:2000+local);
        uint32_t source=choreography.phaseStart(phase)+local;
        if(phase==DemoPhase::Solos)source=choreography.soloStart(r)+local;
        if(phase==DemoPhase::Relay)source+=r*1400;
        if(angle()){
            // Direct angle checks share the regular turn's visuals. Only the
            // requested direction and measured cut-off replace that turn.
            const uint32_t length=choreography.phaseLength(phase);
            source=choreography.phaseStart(phase)+(local<length?local:length-1);
        }
        DemoFrame f=choreography.frame(r,source);
        if(angle()){
            f.local=local;f.left=f.right=0;
            if(choreography.config.motion&&local<angleMs()){
                const bool left=step==DemoTestStep::Left45||step==DemoTestStep::Left90;
                f.left=left?-90:90;f.right=-f.left;
            }
        }
        return f;
    }
private:
    bool angle()const{return unsigned(step)>=unsigned(DemoTestStep::Left45);}
    uint32_t countdown()const{return step==DemoTestStep::Sequence?3000:1000;}
    uint32_t angleMs()const {
        const auto& c=choreography.config;
        if(step==DemoTestStep::Left45)return c.left45Ms[robot];
        if(step==DemoTestStep::Right45)return c.right45Ms[robot];
        if(step==DemoTestStep::Left90)return c.leftMs[robot];
        return c.rightMs[robot];
    }
    unsigned stageCount()const{return step==DemoTestStep::Sequence?9:step==DemoTestStep::Animations?3:1;}
    DemoPhase stage(unsigned i)const {
        static const DemoPhase sequence[]={DemoPhase::Reverse,DemoPhase::Partners,DemoPhase::PartnerHello,
            DemoPhase::Front,DemoPhase::AudienceHello,DemoPhase::Solos,DemoPhase::Home,DemoPhase::Relay,DemoPhase::Finale};
        if(step==DemoTestStep::Sequence)return i<9?sequence[i]:DemoPhase::Done;
        if(step==DemoTestStep::Animations)return i==0?DemoPhase::Solos:i==1?DemoPhase::Relay:DemoPhase::Finale;
        switch(step){
            case DemoTestStep::Reverse:return DemoPhase::Reverse;
            case DemoTestStep::Partners:return DemoPhase::Partners;
            case DemoTestStep::PartnerHello:return DemoPhase::PartnerHello;
            case DemoTestStep::Front:return DemoPhase::Front;
            case DemoTestStep::AudienceHello:return DemoPhase::AudienceHello;
            case DemoTestStep::Solo:return DemoPhase::Solos;
            case DemoTestStep::Home:return DemoPhase::Home;
            default:return DemoPhase::Partners;
        }
    }
    uint32_t stageLength(unsigned i)const {
        if(angle())return angleMs()+400;
        const auto& c=choreography.config;
        switch(stage(i)){
            case DemoPhase::Reverse:return c.motion&&c.measured?c.reverseMs[robot]+400:2400;
            case DemoPhase::Partners:case DemoPhase::Front:
                return c.motion?(c.leftMs[robot]>c.rightMs[robot]?c.leftMs[robot]:c.rightMs[robot])+400:1400;
            case DemoPhase::PartnerHello:case DemoPhase::AudienceHello:
                return c.motion&&c.measured?2*choreography.cycleMs(robot)+400:2800;
            case DemoPhase::Solos:return choreography.soloLength(robot);
            case DemoPhase::Home:return c.motion&&c.measured?c.forwardMs[robot]+400:2400;
            case DemoPhase::Relay:return 1400;
            case DemoPhase::Finale:return choreography.phaseLength(DemoPhase::Finale);
            default:return 0;
        }
    }
};
}
