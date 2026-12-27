#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/CommandRouter.h"
#pragma once
#include <WiFi.h>
#include <lwip/sockets.h>
#include <fcntl.h>
#include <errno.h>
#include "GatewayState.h"

namespace gateway {
class CommandRouter {
public:
    bool begin() {
        fd_=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(fd_<0)return false;
        fcntl(fd_,F_SETFL,O_NONBLOCK);
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(4210);addr.sin_addr.s_addr=INADDR_ANY;
        return bind(fd_,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0;
    }
    void receive(uint32_t) {
        for(int n=0;n<4;++n) {
            char packet[bfcs::WireLimit];sockaddr_in sender{};socklen_t size=sizeof(sender);
            int count=recvfrom(fd_,packet,sizeof(packet),MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&sender),&size);
            if(count<0)break;
            // Timestamp this datagram, not the start of a batch. A packet may
            // arrive while an earlier one is being decoded; an older timestamp
            // would shift its clock mapping into the future and invalidate TTLs.
            const uint32_t receivedAt=millis();
            if(count<=0||count>=int(sizeof(packet))||ntohs(sender.sin_port)!=4210) {++state.invalidUdp;continue;}
            JsonDocument d;int r=-1;
            // A registered IP is only a key-selection hint, never authority:
            // the signature and signed robot ID are always checked. Invalid
            // signatures from a known address never fall back to another key.
            int known=-1;
            for(int i=0;i<4;++i)if(state.core.robots[i].registered&&state.core.robots[i].ip==sender.sin_addr.s_addr){known=i;break;}
            if(known>=0) {
                if(bfcs::decode(packet,count,provision::Robots[known].key,d))r=known;
            } else {
                for(int i=0;i<4;++i)if(bfcs::decode(packet,count,provision::Robots[i].key,d)){r=i;break;}
            }
            if(r<0||bfcs::robotIndex(d["robot_id"]|"")!=r||!bfcs::hexNonce(d["boot"]|"")||
               !d["sequence"].is<uint32_t>()||!d["clock_ms"].is<uint32_t>()) {++state.invalidUdp;continue;}
            auto& robot=state.core.robots[r];const char* type=d["type"]|"";
            uint32_t sequence=d["sequence"];
            if(same(type,"HELLO")) {
                const char* mac=d["mac"]|"",*profile=d["profile"]|"",*firmware=d["firmware"]|"";
                uint8_t bin[6];char macCompact[13];int j=0;
                if(strlen(mac)!=17) {++state.invalidUdp;continue;}
                for(int k=0;k<17;++k)if(k%3!=2&&j<12)macCompact[j++]=char(tolower(mac[k]));
                macCompact[12]=0;
                if(!bfcs::fromHex(macCompact,bin,6)||!same(profile,provision::Robots[r].profile)||strlen(firmware)>23||!strlen(firmware)||
                   (provision::Robots[r].mac[0]&&strcasecmp(mac,provision::Robots[r].mac))||
                   !d["routines"].is<unsigned>()||(d["routines"].as<unsigned>()&7)!=7||d["routines"].as<unsigned>()>63||!d["hello_sequence"].is<uint32_t>()) {++state.invalidUdp;continue;}
                if(!d["features"].isNull()&&(!d["features"].is<unsigned>()||d["features"].as<unsigned>()!=1||
                    !d["modes"].is<unsigned>()||d["modes"].as<unsigned>()>15||!d["effects"].is<unsigned>()||d["effects"].as<unsigned>()>bfcs::AllEffects)){++state.invalidUdp;continue;}
                if(!d["servo_limit"].isNull()&&(!d["servo_limit"].is<unsigned>()||d["servo_limit"].as<unsigned>()>30)){++state.invalidUdp;continue;}
                IPAddress announced;if(!announced.fromString(d["ip"]|"")||uint32_t(announced)!=sender.sin_addr.s_addr) {++state.invalidUdp;continue;}
                bool fresh=!robot.registered||!same(robot.boot,d["boot"]|"")||robot.ip!=sender.sin_addr.s_addr;
                if(fresh) {
                    if (robot.owner >= 0) state.core.release(r);
                    robot = bfcs::Robot{};
                    robot.registered=true;robot.ip=sender.sin_addr.s_addr;
                    strncpy(robot.boot,d["boot"],16);bfcs::randomHex(robot.epoch,8);
                    strncpy(robot.mac,mac,17);strncpy(robot.profile,profile,31);strncpy(robot.firmware,firmware,23);
                    robot.routines=d["routines"];robot.differential=d["differential"].is<bool>()&&d["differential"].as<bool>();
                    pending_[r]=Pending{};helloSequence_[r]=0;
                    state.core.log(receivedAt,"Robot registration pending fresh epoch telemetry");
                }
                if(!bfcs::newer(sequence,helloSequence_[r]))continue;
                helloSequence_[r]=sequence;
                robot.modes=(d["modes"]|0u)&9u;robot.effects=d["effects"]|0u;
                const unsigned demoVersion=d["demo"].is<unsigned>()?d["demo"].as<unsigned>():0;
                robot.demoVersion=demoVersion==1||demoVersion==2?demoVersion:0;
                robot.demo=robot.demoVersion!=0;
                robot.servoLimit=d["servo_limit"]|30u;
                JsonDocument welcome;welcome["version"]=1;welcome["type"]="WELCOME";
                welcome["robot_id"]=d["robot_id"];welcome["boot"]=robot.boot;welcome["epoch"]=robot.epoch;
                welcome["hello_sequence"]=d["hello_sequence"];
                char response[bfcs::WireLimit];size_t length=bfcs::encode(welcome,provision::Robots[r].key,response);
                transmit(r,response,length);continue;
            }
            if(!robot.registered||robot.ip!=sender.sin_addr.s_addr||!same(robot.boot,d["boot"]|"")||
               !same(robot.epoch,d["epoch"]|"")||(!same(type,"STATUS")&&!same(type,"ACK"))||
               !bfcs::newer(sequence,robot.telemetrySequence)||!d["routine"].is<unsigned>()||d["routine"].as<unsigned>()>6||
               !d["last_command"].is<uint32_t>()) {++state.invalidUdp;continue;}
            const char* movement=d["movement"]|"";bfcs::Direction direction;
            if(!same(movement,"STOP")&&!same(movement,"AUTO")&&!same(movement,"DRIVE")&&!same(movement,"ROUTINE")&&!bfcs::directionFrom(movement,direction)) {++state.invalidUdp;continue;}
            bfcs::AutoMode mode=bfcs::AutoMode::Manual;bfcs::SensorSnapshot sensor;
            if(robot.modes||robot.effects){
                if((!same(d["mode"]|"","MANUAL")&&!bfcs::modeFrom(d["mode"]|"",mode))||
                   !bfcs::parseSensors(d["s"],sensor,receivedAt)||!d["ir"].is<uint32_t>()){++state.invalidUdp;continue;}
            }
            if(robot.telemetrySequence) {uint32_t delta=sequence-robot.telemetrySequence;if(delta>1)robot.gaps+=delta-1;}
            if(robot.demo&&!d["estop"].is<uint32_t>()){++state.invalidUdp;continue;}
            bool midiPlaying=false;
            if(!d["mr"].isNull()){
                if(!d["mr"].is<unsigned>()||!d["mc"].is<unsigned>()||!d["mp"].is<bool>()||
                   d["mr"].as<unsigned>()>d["mc"].as<unsigned>()||d["mc"].as<unsigned>()>bfcs::MidiMaxNotes){++state.invalidUdp;continue;}
                robot.midiReceived=d["mr"];robot.midiCount=d["mc"];midiPlaying=d["mp"].as<bool>();
            }
            robot.telemetrySequence=sequence;++robot.rx;
            robot.lastSeen=receivedAt;robot.robotClock=d["clock_ms"];robot.confirmed=true;
            state.core.reportMidiPlayback(r,midiPlaying,receivedAt);
            robot.routine=d["routine"];strncpy(robot.movement,movement,15);
            robot.mode=mode;robot.sensors=sensor;robot.irCode=d["ir"]|0u;
            robot.heap=d["heap"]|0u;robot.minHeap=d["min_heap"]|0u;robot.stack=d["stack"]|0u;robot.watchdogStops=d["watchdog_stops"]|0u;
            robot.emergencyStops=d["estop"]|0u;
            if(same(type,"ACK")&&d["ack"].is<uint32_t>()) {
                uint32_t ack=d["ack"];const char* result=d["result"]|"";
                if(same(result,"OK")||same(result,"DUPLICATE")) {
                    if(ack==lastSent_[r]) {robot.ackRtt=receivedAt-sentAt_[r];robot.ackSequence=ack;}
                    if(pending_[r].active&&ack==pending_[r].sequence) {
                        robot.ackRtt=receivedAt-pending_[r].firstSent;robot.ackSequence=ack;
                        if(pending_[r].stop) {
                            robot.stopPending=false;robot.farewellPending=false;
                            ++state.core.ownershipRevision;
                        }
                        pending_[r].active=false;
                    }
                }
            }
        }
    }
    bool command(int r,bfcs::Command c,uint32_t now,bool important=false) {
        auto& robot=state.core.robots[r];
        if(!state.core.healthy(r,now))return false;
        if(important&&pending_[r].active&&c.action!=bfcs::Action::Stop)return false;
        // STOP cancels an older pending routine. Motion cannot bypass a STOP barrier.
        if(c.action!=bfcs::Action::Stop&&robot.stopPending)return false;
        JsonDocument d;char id[7];bfcs::robotId(r,id);
        c.sequence=++robot.txSequence;if(!c.sequence)c.sequence=++robot.txSequence;
        d["version"]=1;d["type"]="COMMAND";d["robot_id"]=id;d["boot"]=robot.boot;d["epoch"]=robot.epoch;
        d["sequence"]=c.sequence;d["ttl_ms"]=c.ttl;
        d["deadline_ms"]=robot.robotClock+uint32_t(now-robot.lastSeen)+c.ttl;
        switch(c.action) {
            case bfcs::Action::Stop:d["command"]="STOP";if(c.farewell)d["farewell"]=true;if(c.demoArm)d["demo_arm"]=true;break;
            case bfcs::Action::Move:d["command"]="MOVE";d["direction"]=bfcs::directionName(c.direction);d["speed"]=c.speed;break;
            case bfcs::Action::Drive:d["command"]="DRIVE";d["left"]=c.left;d["right"]=c.right;break;
            case bfcs::Action::Mode:d["command"]="MODE";d["mode"]=bfcs::modeName(c.mode);d["speed"]=c.speed;d["threshold"]=c.threshold;break;
            case bfcs::Action::Effect:{
                d["command"]="EFFECT";d["effect"]=bfcs::effectName(c.effect);d["value"]=c.value;d["duration_ms"]=c.duration;
                if(c.effect==bfcs::Effect::MidiChunk){char hex[129];bfcs::toHex(c.notes,c.duration*4,hex);d["notes"]=hex;}
                if(c.effect==bfcs::Effect::Matrix){char hex[17];bfcs::toHex(c.pixels,8,hex);d["pixels"]=hex;}break;
            }
            case bfcs::Action::Routine:d["command"]="ROUTINE";d["routine"]=c.routine;break;
            case bfcs::Action::Lease:d["command"]="LEASE";break;
        }
        char packet[bfcs::WireLimit];size_t length=bfcs::encode(d,provision::Robots[r].key,packet);
        if(!length)return false;
        lastSent_[r]=c.sequence;sentAt_[r]=now;
        if(important) {
            auto& p=pending_[r];p.active=true;p.stop=c.action==bfcs::Action::Stop;p.sequence=c.sequence;
            p.firstSent=p.lastSent=now;p.attempts=1;p.length=length;memcpy(p.packet,packet,length);p.ttl=c.ttl;
            if(p.stop)robot.stopPending=true;
        }
        return transmit(r,packet,length);
    }
    void safety(uint32_t now) {
        for(int r=0;r<4;++r) {
            auto& p=pending_[r];auto& robot=state.core.robots[r];
            if(robot.stopPending && p.active && !p.stop) p.active=false;
            if(p.active&&bfcs::elapsed(now,p.firstSent,p.ttl)) {
                ++state.ackTimeouts;p.active=false;
                // Failed important command cannot leave a robot controllable.
                state.core.suspendRobot(r);state.core.log(now,"Command ACK timeout; robot locked, reservation retained");
            }
            if(p.active&&p.attempts<3&&bfcs::elapsed(now,p.lastSent,70)) {
                transmit(r,p.packet,p.length);p.lastSent=now;++p.attempts;++state.retries;
            }
            if(state.core.healthy(r,now)&&robot.stopPending&&!p.active) {
                bfcs::Command stop;stop.action=bfcs::Action::Stop;stop.farewell=robot.farewellPending;command(r,stop,now,true);
            }
        }
    }
private:
    struct Pending {bool active=false,stop=false;uint32_t sequence=0,firstSent=0,lastSent=0;uint16_t ttl=250;uint8_t attempts=0;size_t length=0;char packet[bfcs::WireLimit]={};};
    int fd_=-1;Pending pending_[4];uint32_t helloSequence_[4]={},lastSent_[4]={},sentAt_[4]={};
    bool transmit(int r,const char* packet,size_t n) {
        if(!n)return false;
        sockaddr_in dest{};dest.sin_family=AF_INET;dest.sin_port=htons(4210);dest.sin_addr.s_addr=state.core.robots[r].ip;
        bool ok=sendto(fd_,packet,n,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&dest),sizeof(dest))==int(n);
        if(ok)++state.tx;else ++state.sendErrors;return ok;
    }
} router;
}
