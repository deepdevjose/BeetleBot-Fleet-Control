#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/GatewayState.h"
#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include <esp_http_server.h>
#include "../../src/fleet/FleetCore.h"
#include "../../src/fleet/WireProtocol.h"
#include "../../src/fleet/ProvisionedConfig.h"

namespace gateway {
struct PasswordRecord { uint8_t salt[16], hash[32]; uint32_t revision=1; bool enabled=true; };
struct Inbound { int fd=-1; uint32_t connection=0, received=0; bool disconnect=false; char body[384]={}; };
struct Outbound { int fd=-1; uint32_t connection=0; size_t size=0; char data[640]={}; };
struct TelemetryOutbound { int fd=-1; uint32_t connection=0; size_t size=0; char data[8192]={}; };
struct SocketContext { int fd; uint32_t connection; };
struct State {
    bfcs::FleetCore core;
    PasswordRecord accounts[bfcs::UserCount];
    SemaphoreHandle_t mutex=nullptr;
    QueueHandle_t inbound=nullptr, urgent=nullptr, outbound=nullptr, telemetry=nullptr;
    httpd_handle_t http=nullptr;
    std::atomic<bool> ready{false};
    std::atomic<bool> fault{false};
    std::atomic<bool> updating{false};
    std::atomic<uint32_t> rebootAt{0};
    uint32_t connectionCounter=0, invalidUdp=0, sendErrors=0, queueDrops=0;
    uint32_t routerStack=0, authStack=0, maxLoopUs=0;
    uint32_t tx=0, retries=0, ackTimeouts=0;
    uint32_t resetReason=0;
} state;
struct Guard { Guard(){xSemaphoreTake(state.mutex,portMAX_DELAY);} ~Guard(){xSemaphoreGive(state.mutex);} };
inline bool same(const char* a,const char* b) { return a&&b&&!strcmp(a,b); }
inline int socketSession(int fd,uint32_t connection) {
    for(int i=0;i<bfcs::SessionCount;++i) {
        auto& s=state.core.sessions[i];
        if(s.used&&s.fd==fd&&s.connection==connection) return i;
    }
    return -1;
}
inline bool out(int fd,uint32_t connection,JsonDocument& doc) {
    // One static scratch object; called only by the router loop, under core lock.
    static Outbound message;
    if(measureJson(doc)>=sizeof(message.data)) { ++state.queueDrops; return false; }
    message.fd=fd; message.connection=connection;
    message.size=serializeJson(doc,message.data,sizeof(message.data));
    if(xQueueSend(state.outbound,&message,0)!=pdTRUE) { ++state.queueDrops; return false; }
    return true;
}
inline void reply(int s,const char* result,uint32_t request,uint32_t now,int robot=-1) {
    JsonDocument d; d["type"]="RESULT"; d["result"]=result; d["request"]=request; d["server_ms"]=now;
    d["ownership_revision"]=state.core.ownershipRevision;
    if(robot>=0&&robot<bfcs::RobotCount) {
        char id[7];bfcs::robotId(robot,id);const auto& unit=state.core.robots[robot];
        d["command_sequence"]=unit.txSequence;
        d["robot_id"]=id;d["owner"]=state.core.sessionName(unit.owner);
        d["locked"]=unit.locked;d["stop_pending"]=unit.stopPending;
        d["controllable"]=state.core.controllable(robot,now);
    }
    auto& session=state.core.sessions[s]; out(session.fd,session.connection,d);
}
}
