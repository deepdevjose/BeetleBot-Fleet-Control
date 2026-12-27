#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/MidiPlayer.h"
#pragma once
#include "LightingController.h"
#include "fleet/FleetCore.h"

// Bounded RAM upload. No filesystem writes, delays or network timing in playback.
class MidiPlayer {
public:
    explicit MidiPlayer(LightingController& lights):lights_(lights){}
    void stop(){playing_=false;lights_.silence();}
    void begin(uint16_t count){stop();count_=count<=bfcs::MidiMaxNotes?count:0;received_=0;totalMs_=0;}
    bool append(uint16_t offset,uint16_t count,const uint8_t* data){
        if(!count_||!count||offset>received_||count>bfcs::MidiChunkNotes||offset+count>count_)return false;
        if(offset<received_){ // Retransmitted chunks must be identical.
            if(offset+count>received_)return false;
            for(unsigned i=0;i<count;++i)if(notes_[offset+i].hz!=read(data+i*4)||notes_[offset+i].ms!=read(data+i*4+2))return false;
            return true;
        }
        uint32_t total=totalMs_;
        for(unsigned i=0;i<count;++i){const auto hz=read(data+i*4),ms=read(data+i*4+2);if((hz&&(hz<100||hz>3000))||ms<10||ms>10000)return false;total+=ms;}
        if(total>300000)return false;
        for(unsigned i=0;i<count;++i)notes_[received_++]={read(data+i*4),read(data+i*4+2)};
        totalMs_=total;return true;
    }
    bool play(uint32_t now){if(!count_||received_!=count_)return false;stop();index_=0;playing_=true;deadline_=now;update(now);return true;}
    void update(uint32_t now){
        if(!playing_||int32_t(now-deadline_)<0)return;
        // Skip expired events after a delayed loop, never play a burst of stale notes.
        while(index_<count_&&int32_t(now-deadline_)>=0){
            auto note=notes_[index_++];deadline_+=note.ms;
            if(int32_t(deadline_-now)>0){lights_.silence();if(note.hz)lights_.beep(note.hz,uint16_t(deadline_-now),now);return;}
        }
        if(index_==count_){playing_=false;lights_.silence();}
    }
    uint16_t received()const{return received_;}
    uint16_t count()const{return count_;}
    bool playing()const{return playing_;}
private:
    struct Note{uint16_t hz,ms;};
    Note notes_[bfcs::MidiMaxNotes]{};
    LightingController& lights_;
    uint16_t count_=0,received_=0,index_=0;
    uint32_t totalMs_=0,deadline_=0;
    bool playing_=false;
    static uint16_t read(const uint8_t* p){return uint16_t((p[0]<<8)|p[1]);}
};
