#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/RobotFleetClient.h"
#pragma once
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Preferences.h>
#include <Wire.h>
#include "ProvisionedConfig.h"
#include "WireProtocol.h"

// Adapter callback reuses the existing motor/showcase implementation.
class RobotFleetClient {
public:
    using Apply = void (*)(const bfcs::Command&, uint32_t);
    using Stop = void (*)(uint32_t);
    using Telemetry=void(*)(JsonDocument&,uint32_t);
    RobotFleetClient(Apply apply,Stop stop,Telemetry telemetry=nullptr): apply_(apply),stop_(stop),telemetry_(telemetry) {}
    bool begin(uint32_t now) {
        Preferences p;
        if (!p.begin("bfcs-id",false)) return false;
        const uint8_t stored=p.getUChar("id",0);
        if (stored && stored!=ROBOT_ID) { p.end(); Serial.println("[BFCS] Identity conflict: commissioning required."); return false; }
        if (!stored && p.putUChar("id",ROBOT_ID)!=1) { p.end(); return false; }
        p.end();
        Wire.setTimeOut(10); // Bound a disconnected matrix transaction in the motor-control loop.
        bfcs::robotId(ROBOT_ID-1,id_); bfcs::randomHex(boot_,8);
        WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setSleep(false);
        WiFi.setAutoReconnect(true); WiFi.setHostname(id_);
        // Four static robot addresses avoid the SDK's eight-client DHCP limit.
        if (!WiFi.config(IPAddress(192,168,4,10+ROBOT_ID),IPAddress(192,168,4,1),IPAddress(255,255,255,0))) return false;
        WiFi.begin(provision::SSID,provision::OpenAccessPoint?nullptr:provision::WifiPassword);
        retryAt_=now; ready_=true;
        Serial.printf("[BFCS] %s profile=%s fw=%s; Wi-Fi connecting.\n",id_,profile().profile,Firmware);
        return true;
    }
    void tick(uint32_t now,bool routineActive,bool modeActive=false) {
        checkWatchdog(now);
        if (gate_.active() && routine_ && !routineActive) { gate_.stop(); routine_=0; mode_=bfcs::AutoMode::Manual; movement_="STOP"; }
        if(gate_.active()&&mode_!=bfcs::AutoMode::Manual&&!modeActive){gate_.stop();mode_=bfcs::AutoMode::Manual;movement_="STOP";}
        if (!ready_) return;
        if (WiFi.status()!=WL_CONNECTED) {
            if (connected_) { stop_(now); gate_.reset(); registered_=false; udp_.stop(); connected_=false; }
            if (bfcs::elapsed(now,retryAt_,5000)) { retryAt_=now; WiFi.reconnect(); }
            return;
        }
        if (!connected_) {
            connected_=udp_.begin(Port); registered_=false; gate_.reset(); stop_(now);
            if (!connected_) return;
            lastHello_=now-1000; lastStatus_=now-100;
        }
        if (bfcs::elapsed(now,lastHello_,1000)) { lastHello_=now; ++helloSequence_; send("HELLO",now); }
        for (uint8_t n=0;n<4;++n) {
            int size=udp_.parsePacket(); if (!size) break;
            if (size>=int(bfcs::WireLimit) || udp_.remoteIP()!=IPAddress(192,168,4,1) || udp_.remotePort()!=Port) { udp_.clear(); continue; }
            char packet[bfcs::WireLimit]; int got=udp_.read(packet,sizeof(packet)-1);
            if (got<=0) continue;
            packet[got]=0; receive(packet,got,millis());
        }
        checkWatchdog(millis());
        if (registered_ && bfcs::elapsed(now,lastStatus_,100)) { lastStatus_=now; send("STATUS",now); }
    }
    void checkWatchdog(uint32_t now) {
        if (gate_.expired(now)) { if(demoArmed_)demoStopped_=true;stop_(now); gate_.stop(); routine_=0; mode_=bfcs::AutoMode::Manual; movement_="STOP"; ++watchdogStops_; }
    }
    bool locksIR(uint32_t now) const { return gate_.active() || (registered_ && !bfcs::elapsed(now,lastControl_,400)); }
    void localStop(uint32_t now) {
        ++emergencyStops_;
        if(demoArmed_)demoStopped_=true;
        stop_(now); gate_.stop(); routine_=0; mode_=bfcs::AutoMode::Manual; movement_="STOP";
        // A lease after an IR emergency stop cannot restart the routine.
        if (registered_) send("STATUS",now);
    }
private:
    static constexpr uint16_t Port=4210;
    static constexpr const char* Firmware="bfcs-1.6.0-motion";
    Apply apply_; Stop stop_;Telemetry telemetry_; WiFiUDP udp_; bfcs::MotorWatchdog gate_;
    char id_[7]={},boot_[17]={},epoch_[17]={};
    bool ready_=false,connected_=false,registered_=false;
    uint32_t retryAt_=0,lastHello_=0,lastStatus_=0,helloSequence_=0,statusSequence_=0,lastControl_=0,watchdogStops_=0;
    uint32_t emergencyStops_=0;
    bool demoArmed_=false,demoStopped_=false;
    bfcs::AutoMode mode_=bfcs::AutoMode::Manual;
    uint8_t routine_=0; const char* movement_="STOP";
    const provision::RobotProfile& profile() const { return provision::Robots[ROBOT_ID-1]; }
    void send(const char* type,uint32_t now,uint32_t ack=0,const char* result="OK") {
        JsonDocument d; d["version"]=1; d["type"]=type; d["robot_id"]=id_; d["boot"]=boot_;
        d["epoch"]=epoch_; d["sequence"]=!strcmp(type,"HELLO")?helloSequence_:++statusSequence_; d["clock_ms"]=now;
        d["hello_sequence"]=helloSequence_;
        if (!strcmp(type,"HELLO")) {
            d["firmware"]=Firmware; d["profile"]=profile().profile; d["mac"]=WiFi.macAddress();
            d["ip"]=WiFi.localIP().toString(); d["routines"]=63;d["differential"]=true;d["demo"]=2;
        } else {
            d["ack"]=ack; d["result"]=result; d["last_command"]=gate_.sequence();
            d["movement"]=movement_; d["routine"]=routine_; d["heap"]=ESP.getFreeHeap();
            d["min_heap"]=ESP.getMinFreeHeap(); d["stack"]=uxTaskGetStackHighWaterMark(nullptr);
            d["watchdog_stops"]=watchdogStops_;
            d["estop"]=emergencyStops_;
        }
        d["mode"]=bfcs::modeName(mode_);if(telemetry_)telemetry_(d,now);
        char packet[bfcs::WireLimit]; size_t n=bfcs::encode(d,profile().key,packet);
        if (n && udp_.beginPacket(IPAddress(192,168,4,1),Port)) { udp_.write(reinterpret_cast<uint8_t*>(packet),n); udp_.endPacket(); }
    }
    void receive(const char* packet,size_t length,uint32_t now) {
        JsonDocument d;
        if (!bfcs::decode(packet,length,profile().key,d) || strcmp(d["robot_id"] | "",id_) || strcmp(d["boot"] | "",boot_)) return;
        const char* type=d["type"] | "";
        if (!strcmp(type,"WELCOME")) {
            if (!d["hello_sequence"].is<uint32_t>() || d["hello_sequence"].as<uint32_t>()!=helloSequence_ ||
                bfcs::elapsed(now,lastHello_,400) || !bfcs::hexNonce(d["epoch"] | "")) return;
            const char* epoch=d["epoch"];
            if (!registered_ || strcmp(epoch,epoch_)) {
                stop_(now); gate_.reset(); routine_=0; mode_=bfcs::AutoMode::Manual; movement_="STOP";
                memcpy(epoch_,epoch,17); registered_=true;
            }
            send("STATUS",now); return;
        }
        if (!registered_ || strcmp(type,"COMMAND") || strcmp(d["epoch"] | "",epoch_)) return;
        bfcs::Command c;
        if (!bfcs::parseCommand(d,c)) return;
        // Delayed/in-flight DRIVE packets must not restart a demo after OK or
        // watchdog expiry. Only a fresh signed STOP barrier releases this latch.
        if(demoStopped_&&c.action!=bfcs::Action::Stop&&c.action!=bfcs::Action::Effect) {
            send("ACK",now,c.sequence,"REJECTED");return;
        }
        auto result=gate_.accept(c,now);
        if (result==bfcs::MotorWatchdog::Result::Rejected) { send("ACK",now,c.sequence,"REJECTED"); return; }
        if (result==bfcs::MotorWatchdog::Result::Accepted) {
            lastControl_=now;
            if(c.action==bfcs::Action::Stop){demoArmed_=c.demoArm;demoStopped_=false;}
            if (c.action==bfcs::Action::Stop) { stop_(now); routine_=0; mode_=bfcs::AutoMode::Manual; movement_="STOP"; if(c.farewell){bfcs::Command goodbye;goodbye.action=bfcs::Action::Effect;goodbye.effect=bfcs::Effect::Melody;goodbye.value=1;apply_(goodbye,now);} }
            else if (c.action==bfcs::Action::Move) { apply_(c,now); routine_=0;mode_=bfcs::AutoMode::Manual; movement_=bfcs::directionName(c.direction); }
            else if (c.action==bfcs::Action::Drive) {apply_(c,now);routine_=0;mode_=bfcs::AutoMode::Manual;movement_=(c.left||c.right)?"DRIVE":"STOP";}
            else if(c.action==bfcs::Action::Mode){apply_(c,now);routine_=0;mode_=c.mode;movement_="AUTO";}
            else if(c.action==bfcs::Action::Effect){apply_(c,now);}
            else if (c.action==bfcs::Action::Routine) { apply_(c,now); routine_=c.routine;mode_=bfcs::AutoMode::Manual; movement_="ROUTINE"; }
        }
        send("ACK",now,c.sequence,result==bfcs::MotorWatchdog::Result::Duplicate?"DUPLICATE":"OK");
    }
};
