#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/SoundPlayer.h"
#pragma once
#include "LightingController.h"

// Short built-in sounds run locally; no sleeps or network-timed notes.
class SoundPlayer {
public:
    explicit SoundPlayer(LightingController& lights):lights_(lights){}
    void stop(){notes_=nullptr;count_=index_=0;lights_.silence();}
    void play(uint8_t preset,uint32_t now){
        stop();
        static const Note hello[]={{523,100},{659,100},{784,180}};
        static const Note success[]={{659,90},{784,90},{1047,240}};
        static const Note message[]={{880,100},{0,70},{1175,160}};
        static const Note robot[]={{220,70},{440,70},{330,70},{660,70},{880,160}};
        static const Note arcade[]={{523,80},{784,80},{1047,80},{1319,80},{1568,220}};
        static const Note alarm[]={{880,140},{440,140},{880,140},{440,140},{880,140},{440,140}};
        static const Note level[]={{392,80},{523,80},{659,80},{784,80},{1047,80},{1568,220}};
        static const Note calm[]={{523,260},{659,260},{784,260},{659,260},{523,360}};
        static const Note countdown[]={{880,100},{0,160},{880,100},{0,160},{1319,260}};
        static const Note scale[]={{262,200},{294,200},{330,200},{349,200},{392,200},{440,200},{494,200}};
        static const Note goodbye[]={{784,200},{659,200},{523,200},{392,200}};
        switch(preset){
            case 1:select(hello);break;case 2:select(success);break;case 3:select(message);break;
            case 4:select(robot);break;case 5:select(arcade);break;case 6:select(alarm);break;
            case 7:select(level);break;case 8:select(calm);break;case 9:select(countdown);break;
            case 10:select(scale);break;case 11:select(goodbye);break;default:return;
        }
        deadline_=now;update(now);
    }
    void update(uint32_t now){
        if(!notes_||int32_t(now-deadline_)<0)return;
        // Delayed loops skip expired notes rather than replaying a burst.
        while(index_<count_&&int32_t(now-deadline_)>=0){
            const Note note=notes_[index_++];deadline_+=note.ms;
            if(int32_t(deadline_-now)>0){lights_.silence();if(note.hz)lights_.beep(note.hz,uint16_t(deadline_-now),now);return;}
        }
        if(index_==count_)stop();
    }
    bool playing()const{return notes_!=nullptr;}
private:
    struct Note{uint16_t hz,ms;};
    LightingController& lights_;
    const Note* notes_=nullptr;
    uint8_t count_=0,index_=0;
    uint32_t deadline_=0;
    template<size_t N> void select(const Note(&notes)[N]){notes_=notes;count_=N;}
};
