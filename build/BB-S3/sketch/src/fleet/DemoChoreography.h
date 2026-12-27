#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/DemoChoreography.h"
#pragma once
#include "FleetCore.h"
#include "../MatrixFrames.h"
#include "../MatrixRotation.h"

namespace bfcs {
struct DemoConfig {
    bool motion = false;
    bool measured = false;
    // Physical measurements at the fixed effort of 90/255. Zero means unknown.
    uint16_t leftMs[4] = {}, rightMs[4] = {};
    uint16_t left45Ms[4] = {}, right45Ms[4] = {};
    uint16_t reverseMs[4] = {2000,2000,2000,2000}, forwardMs[4] = {2000,2000,2000,2000};
    bool validFor(int r) const {
        if(r<0||r>=4)return false;
        if(!motion)return true;
        if(leftMs[r]<100||leftMs[r]>6000||rightMs[r]<100||rightMs[r]>6000)return false;
        if(measured&&(left45Ms[r]<100||left45Ms[r]>6000||right45Ms[r]<100||right45Ms[r]>6000||
                      reverseMs[r]<100||reverseMs[r]>6000||forwardMs[r]<100||forwardMs[r]>6000))return false;
        return true;
    }
    bool valid() const {
        for(int r=0;r<4;++r)if(!validFor(r))return false;
        return true;
    }
    uint16_t turnWindow() const {
        uint16_t longest=0;
        for (unsigned r=0;r<4;++r) {
            if (leftMs[r]>longest) longest=leftMs[r];
            if (rightMs[r]>longest) longest=rightMs[r];
        }
        return motion?longest+400:1400;
    }
};
enum class DemoPhase:uint8_t {Countdown,Reverse,Partners,PartnerHello,Front,AudienceHello,Solos,Home,Relay,Finale,Done};
inline const char* demoPhaseName(DemoPhase phase) {
    static const char* const names[]={"Cuenta atrás","Reversa","Giro por parejas","Saludo por parejas","Mirando al frente","Saludo al público","Solos I · O · T · ♥","Regreso a la fila","Relevo I · O · T · ♥","Final respiración","Demo terminada"};
    return names[unsigned(phase)];
}
struct DemoFrame {
    DemoPhase phase=DemoPhase::Done;
    uint32_t local=0;
    int16_t left=0,right=0;
    uint8_t pixels[8]={},brightness=10;
    uint32_t color=0;
    uint16_t hz=0;
    uint32_t noteKey=0;
};
class DemoChoreography {
public:
    DemoConfig config;
    static constexpr uint32_t Palette[4]={0x00cde8,0x38e08c,0xffad28,0xff316e};
    uint32_t linearWindow(bool reverse) const {
        uint32_t longest=2000;
        if(config.motion&&config.measured){longest=0;for(unsigned r=0;r<4;++r){uint32_t ms=reverse?config.reverseMs[r]:config.forwardMs[r];if(ms>longest)longest=ms;}}
        return longest+400;
    }
    uint32_t cycleMs(unsigned r) const {
        const bool left=r%2==0;
        return 2u*(left?config.left45Ms[r]:config.right45Ms[r])+(left?config.rightMs[r]:config.leftMs[r])+400;
    }
    uint32_t helloWindow() const {
        if(!config.motion||!config.measured)return 2800;
        uint32_t longest=0;for(unsigned r=0;r<4;++r)if(cycleMs(r)>longest)longest=cycleMs(r);
        return 2*longest+400;
    }
    uint32_t soloLength(unsigned r) const {
        if(!config.motion||!config.measured)return 6000;
        const uint32_t ms=(2+r)*cycleMs(r)+600;
        return ms>6000?ms:6000;
    }
    uint32_t solosWindow() const {uint32_t ms=0;for(unsigned r=0;r<4;++r)ms+=soloLength(r);return ms;}
    uint32_t phaseLength(DemoPhase phase) const {
        switch(phase){
            case DemoPhase::Countdown:return 3000;
            case DemoPhase::Reverse:return linearWindow(true);
            case DemoPhase::Partners:case DemoPhase::Front:return config.turnWindow();
            case DemoPhase::PartnerHello:case DemoPhase::AudienceHello:return helloWindow();
            case DemoPhase::Solos:return solosWindow();
            case DemoPhase::Home:return linearWindow(false);
            case DemoPhase::Relay:return 11200;
            case DemoPhase::Finale:return 10000;
            case DemoPhase::Done:return 0;
        }
        return 0;
    }
    uint32_t phaseStart(DemoPhase phase) const {
        uint32_t at=0;for(unsigned p=0;p<unsigned(phase)&&p<unsigned(DemoPhase::Done);++p)at+=phaseLength(DemoPhase(p));
        return at;
    }
    uint32_t soloStart(unsigned r) const {
        uint32_t at=phaseStart(DemoPhase::Solos);for(unsigned i=0;i<r&&i<4;++i)at+=soloLength(i);
        return at;
    }
    uint32_t duration() const {return phaseStart(DemoPhase::Done);}
    DemoPhase locate(uint32_t elapsed,uint32_t& local) const {
        for(unsigned p=0;p<10;++p) {
            const auto phase=DemoPhase(p);const uint32_t length=phaseLength(phase);
            if(elapsed<length){local=elapsed;return phase;}
            elapsed-=length;
        }
        local=0;return DemoPhase::Done;
    }
    static void identity(unsigned r,uint8_t out[8]) {
        const uint8_t* glyph=r==0?MatrixFrames::I_FULL:r==1?MatrixFrames::O_FULL:r==2?MatrixFrames::T_FULL:MatrixFrames::HEART_FULL;
        memcpy(out,glyph,8);
        // Heart is stored in mounting coordinates; Matrix effects rotate output.
        if(r==3)for(unsigned i=0;i<3;++i){uint8_t temp[8];MatrixRotation::counterClockwise(out,temp);memcpy(out,temp,8);}
    }
    // Smoothstep easing: no on/off blink or sudden jump at the cycle boundary.
    static uint8_t breathe(uint32_t elapsed,uint32_t period=3200) {
        uint32_t p=elapsed%period,half=period/2;
        if(p>half)p=period-p;
        const uint32_t x=p*255/half;
        return 2+uint32_t(x*x*(765-2*x))*12/16581375u;
    }
    DemoFrame frame(unsigned r,uint32_t elapsed) const {
        DemoFrame f;f.phase=locate(elapsed,f.local);identity(r,f.pixels);f.color=Palette[r];
        f.brightness=breathe(elapsed+r*240);
        f.noteKey=elapsed/250+1;
        const bool odd=(r%2)==0;
        switch(f.phase) {
            case DemoPhase::Countdown:
                ring(f.pixels,6-int(f.local/1000));
                if(r==0&&f.local%1000<180)f.hz=f.local<2000?659:1047;
                f.noteKey=1+f.local/1000;break;
            case DemoPhase::Reverse:
                if(f.local<(config.measured?config.reverseMs[r]:2000))f.left=f.right=-80;
                scan(f.pixels,f.local/90);break;
            case DemoPhase::Partners:
                turn(f,r,odd,odd?config.leftMs[r]:config.rightMs[r]);break;
            case DemoPhase::PartnerHello:
                wiggle(f,r,f.local,2,2400);eyes(f.pixels,odd,f.local);break;
            case DemoPhase::Front:
                turn(f,r,!odd,odd?config.rightMs[r]:config.leftMs[r]);break;
            case DemoPhase::AudienceHello:
                wiggle(f,r,f.local,2,2400);eyes(f.pixels,(f.local/400)%2,f.local);break;
            case DemoPhase::Solos: {
                unsigned solo=0;uint32_t t=f.local;
                while(solo<3&&t>=soloLength(solo)){t-=soloLength(solo);++solo;}
                if(solo==r) {
                    wiggle(f,r,t,2+r,4000);
                    flourish(f.pixels,r,t/100);
                    static const uint16_t tunes[4][8]={{523,659,784,1047,784,659,587,523},{392,494,587,784,740,587,494,392},{440,659,880,784,659,554,659,880},{523,784,1047,988,880,784,659,1047}};
                    if(t<(config.measured&&config.motion?soloLength(r)-500:5250))f.hz=tunes[r][(t/250)%8];
                    f.brightness=12;
                }else {f.brightness=solo>r?10:2;}
                break;
            }
            case DemoPhase::Home:
                if(f.local<(config.measured?config.forwardMs[r]:2000))f.left=f.right=80;
                break;
            case DemoPhase::Relay: {
                const unsigned active=(f.local/1400)%4;
                f.brightness=active==r?14:1;
                if(active==r){flourish(f.pixels,r,f.local/85);if(f.local%1400<200)f.hz=523+r*174;}
                f.noteKey=elapsed-f.local+f.local/1400;break;
            }
            case DemoPhase::Finale:
                flourish(f.pixels,r,f.local/100);
                f.brightness=breathe(f.local+r*500,4000);
                if(r==0&&f.local<2000) {static const uint16_t end[]={523,659,784,1047,0,784,1047,1319};f.hz=end[f.local/250];}
                break;
            case DemoPhase::Done:f.brightness=12;break;
        }
        if(!config.motion)f.left=f.right=0;
        return f;
    }
private:
    static void pixel(uint8_t out[8],int x,int y){if(x>=0&&x<8&&y>=0&&y<8)out[y]|=uint8_t(0x80u>>x);}
    static void ring(uint8_t out[8],int size) {
        memset(out,0,8);const int pad=(8-size)/2;
        for(int i=pad;i<8-pad;++i){pixel(out,i,pad);pixel(out,i,7-pad);pixel(out,pad,i);pixel(out,7-pad,i);}
    }
    static void scan(uint8_t out[8],unsigned frame) {
        memset(out,0,8);const int y=frame%14<7?frame%14:14-frame%14;
        out[y]=0x7e;if(y>0)out[y-1]=0x24;if(y<7)out[y+1]=0x24;
    }
    static void eyes(uint8_t out[8],bool left,uint32_t time) {
        memset(out,0,8);const int shift=left?-1:1;
        for(int y=2;y<=4;++y){pixel(out,2+shift,y);pixel(out,5+shift,y);}
        if(time%1200>850){out[5]=0x42;out[6]=0x3c;}else out[6]=0x18;
    }
    static void flourish(uint8_t out[8],unsigned r,unsigned tick) {
        identity(r,out);
        // Orbiting glints and a diagonal reveal retain the readable identity.
        static const int8_t xy[16][2]={{0,0},{2,0},{4,0},{6,0},{7,0},{7,2},{7,4},{7,6},{7,7},{5,7},{3,7},{1,7},{0,7},{0,5},{0,3},{0,1}};
        const unsigned p=(tick+r*4)%16;pixel(out,xy[p][0],xy[p][1]);
        if(tick%32<7)for(unsigned y=0;y<8;++y)out[y]&=uint8_t(0xffu>>(7-(tick%8)));
    }
    static void pivot(DemoFrame& f,bool left){f.left=left?-90:90;f.right=-f.left;}
    void turn(DemoFrame& f,unsigned,bool left,uint16_t ms) const {if(f.local<ms)pivot(f,left);}
    void wiggle(DemoFrame& f,unsigned r,uint32_t time,unsigned cycles,uint32_t span) const {
        if(!config.motion)return;
        if(config.measured){
            const uint32_t cycle=cycleMs(r);
            if(time>=cycles*cycle)return;
            const uint32_t t=time%cycle;
            const bool firstLeft=r%2==0;
            const uint32_t first=firstLeft?config.left45Ms[r]:config.right45Ms[r];
            const uint32_t opposite=firstLeft?config.rightMs[r]:config.leftMs[r];
            if(t<first)pivot(f,firstLeft);
            else if(t<first+opposite)pivot(f,!firstLeft);
            else if(t<2*first+opposite)pivot(f,firstLeft);
            return;
        }
        if(time>=span)return;
        // Legacy times only: this is an approximate small sway, not a measured 45° turn.
        // Each cycle: left a, right 2a, left a. Separate left/right measured
        // durations make the integral heading change zero in nominal degrees.
        const uint32_t cell=span/cycles,t=time%cell;
        uint32_t divisor=(2u*(config.leftMs[r]+config.rightMs[r])+cell-1)/cell;
        if(divisor<6)divisor=6;
        const uint32_t left=config.leftMs[r]/divisor,right=config.rightMs[r]/divisor;
        if(t<left)pivot(f,true);
        else if(t<left+2*right)pivot(f,false);
        else if(t<2*left+2*right)pivot(f,true);
    }
};
}
