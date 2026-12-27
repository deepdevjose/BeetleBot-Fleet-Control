#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/FleetTelemetry.h"
#pragma once
#include <esp_wifi.h>
#include "GatewayState.h"
#include "DemoManager.h"
namespace gateway {
// Caller holds the state lock. Public views contain no sessions, tokens or event log.
inline void publicFleet(JsonDocument& d,uint32_t now) {
    d["type"]="FLEET";d["version"]=1;d["server_ms"]=now;d["role"]="OBSERVER";d["user"]="";
    d["ownership_revision"]=state.core.ownershipRevision;
    auto demoState=d["demo"].to<JsonObject>();
    demoState["active"]=demo.active();demoState["motion"]=demo.motion();
    demoState["phase"]=demo.phase(now);demoState["progress"]=demo.progress(now);demoState["result"]=demo.reason();
    demoState["duration_ms"]=demo.duration();
    demoState["test_supported"]=true;demoState["test"]=demo.test();demoState["step"]=demo.testStep();
    char testId[7]={};if(demo.testRobot()>=0)bfcs::robotId(demo.testRobot(),testId);
    demoState["robot_id"]=testId;
    auto robots=d["robots"].to<JsonArray>();
    for(int r=0;r<4;++r) {
        auto& robot=state.core.robots[r];auto item=robots.add<JsonObject>();char id[7];bfcs::robotId(r,id);
        item["id"]=id;item["online"]=state.core.healthy(r,now);item["controllable"]=state.core.controllable(r,now)&&!state.core.demoActive;
        item["demo_ready"]=robot.demo;item["demo_version"]=robot.demoVersion;item["mac"]=robot.mac;
        item["owner"]=state.core.sessionName(robot.owner);
        item["locked"]=robot.locked;item["differential"]=robot.differential;
        item["stop_pending"]=robot.stopPending;
        item["modes"]=robot.modes;item["effects"]=robot.effects;item["mode"]=bfcs::modeName(robot.mode);
        item["servo_limit"]=robot.servoLimit;
        item["midi_received"]=robot.midiReceived;item["midi_count"]=robot.midiCount;item["midi_playing"]=robot.midiPlaying;
        auto sensor=item["sensors"].to<JsonObject>();const auto& reading=robot.sensors;
        sensor["ready"]=state.core.healthy(r,now)&&reading.ready;
        if(state.core.healthy(r,now)&&reading.freshDistance(now,reading.angle))sensor["distance_cm"]=reading.cm;else sensor["distance_cm"]=nullptr;
        sensor["line_left"]=reading.lineLeft;sensor["line_right"]=reading.lineRight;sensor["light_left"]=reading.lightLeft;sensor["light_right"]=reading.lightRight;
        sensor["servo_deg"]=reading.angle;item["ir_code"]=robot.irCode;
        sensor["servo_settled"]=reading.headSettled;
        item["assigned_at_ms"]=robot.assignedAt;item["last_seen_ms"]=robot.lastSeen;
        item["age_ms"]=robot.registered?uint32_t(now-robot.lastSeen):0;
        item["movement"]=state.core.healthy(r,now)?robot.movement:"UNKNOWN";
        item["routine"]=state.core.healthy(r,now)?robot.routine:0;item["routines"]=robot.routines;
        item["profile"]=robot.profile;item["firmware"]=robot.firmware;
        item["ack_rtt_ms"]=robot.ackRtt;item["ack_sequence"]=robot.ackSequence;
        item["rx"]=robot.rx;item["sequence_gaps"]=robot.gaps;item["heap"]=robot.heap;
        item["min_heap"]=robot.minHeap;item["stack_free_bytes"]=robot.stack;item["watchdog_stops"]=robot.watchdogStops;
    }
    auto health=d["health"].to<JsonObject>();health["ready"]=state.ready.load();health["stations"]=WiFi.softAPgetStationNum();
    health["max_stations"]=10;health["heap"]=ESP.getFreeHeap();health["min_heap"]=ESP.getMinFreeHeap();
    health["firmware"]="gateway-1.9.0-portal-ota";health["chip"]="ESP32-S3";
    health["updating"]=state.updating.load();
    health["reset_reason"]=state.resetReason;
    health["router_stack_bytes"]=state.routerStack;health["auth_stack_bytes"]=state.authStack;
    health["max_loop_us"]=state.maxLoopUs;health["udp_tx"]=state.tx;health["udp_invalid"]=state.invalidUdp;
    health["udp_send_errors"]=state.sendErrors;health["queue_drops"]=state.queueDrops;
    health["retries"]=state.retries;health["ack_timeouts"]=state.ackTimeouts;

}
inline void fleetTelemetry(uint32_t now) {
    for(int s=0;s<bfcs::SessionCount;++s) {
        auto& session=state.core.sessions[s];if(!state.core.live(s,now))continue;
        JsonDocument d;publicFleet(d,now);
        d["control_expired"]=session.idleExpired;
        d["control_idle_remaining_ms"]=bfcs::elapsed(now,session.lastActivity,bfcs::ControlIdleMs)?0:bfcs::ControlIdleMs-uint32_t(now-session.lastActivity);
        d["user"]=session.name;d["role"]=session.user==0?"ADMIN":"OPERATOR";
        d["session_expires_in_ms"]=bfcs::SessionLifetimeMs-uint32_t(now-session.created);
        if(session.user==0) {
            auto sessions=d["sessions"].to<JsonArray>();
            for(int i=0;i<bfcs::SessionCount;++i) {
                auto& a=state.core.sessions[i];if(!a.used)continue;
                auto item=sessions.add<JsonObject>();item["id"]=i;item["user"]=a.name;item["enabled"]=a.enabled;
                item["connected"]=state.core.live(i,now);item["heartbeat_ms"]=a.lastHeartbeat;
                item["expires_in_ms"]=bfcs::SessionLifetimeMs-uint32_t(now-a.created);
            }
            auto accounts=d["accounts"].to<JsonArray>();
            for (int index = 0; index < bfcs::SessionCount; ++index) {
                const auto& visitor = state.core.sessions[index];
                if (!visitor.used || visitor.user == 0) continue;
                auto item = accounts.add<JsonObject>();
                item["session_id"] = index;
                item["user"] = visitor.name;
                item["enabled"] = visitor.enabled;
            }
            auto events=d["events"].to<JsonArray>();uint32_t count=state.core.eventCount;
            for(uint32_t i=count>12?count-12:0;i<count;++i) {auto e=events.add<JsonObject>();e["at_ms"]=state.core.events[i%32].at;e["text"]=state.core.events[i%32].text;}
        }
        // Telemetry is best effort. AUTH, PONG and command results use their own
        // smaller queue, so a slow observer cannot delay ownership responses.
        static TelemetryOutbound message;
        if(measureJson(d)>=sizeof(message.data)){++state.queueDrops;continue;}
        message.fd=session.fd;message.connection=session.connection;
        message.size=serializeJson(d,message.data,sizeof(message.data));
        if(xQueueSend(state.telemetry,&message,0)!=pdTRUE)++state.queueDrops;
    }
}
}
