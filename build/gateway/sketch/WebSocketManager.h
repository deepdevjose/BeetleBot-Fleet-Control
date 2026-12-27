#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/WebSocketManager.h"
#pragma once
#include "GatewayState.h"
#include "AuthenticationManager.h"
#include "CommandRouter.h"
#include "DemoManager.h"
namespace gateway {
inline void freeSocket(void* context) {
    auto* ctx=static_cast<SocketContext*>(context);
    {Guard g;state.core.disconnected(ctx->fd,ctx->connection);}
    delete ctx;
}
inline esp_err_t websocketHandler(httpd_req_t* r) {
    // IDF 5.5.5 performs the upgrade without calling this handler for HTTP_GET.
    // Authenticate the first frame using a one-use ticket from cookie-protected /api/me.
    auto* ctx=static_cast<SocketContext*>(r->sess_ctx);
    if(ctx) {
        Guard guard;
        const int session=socketSession(ctx->fd,ctx->connection);
        if(!state.core.live(session,millis()))return ESP_FAIL;
    }
    httpd_ws_frame_t frame{};
    if(httpd_ws_recv_frame(r,&frame,0)!=ESP_OK)return ESP_FAIL;
    if(frame.type!=HTTPD_WS_TYPE_TEXT||!frame.final||frame.len==0||frame.len>=sizeof(Inbound::body))return ESP_FAIL;
    Inbound message;message.received=millis();
    frame.payload=reinterpret_cast<uint8_t*>(message.body);
    if(httpd_ws_recv_frame(r,&frame,sizeof(message.body)-1)!=ESP_OK)return ESP_FAIL;
    message.body[frame.len]=0;
    JsonDocument d;if(deserializeJson(d,message.body,frame.len,DeserializationOption::NestingLimit(2)))return ESP_FAIL;
    const char* action=d["action"]|"";
    if(!ctx) {
        if(!d["version"].is<unsigned>()||d["version"].as<unsigned>()!=1||!same(action,"AUTH")||!d["ticket"].is<const char*>())return ESP_FAIL;
        auto* attached=new(std::nothrow) SocketContext;
        if(!attached)return ESP_ERR_NO_MEM;
        bool accepted=false;int replacedFd=-1;
        {Guard g;
            attached->fd=httpd_req_to_sockfd(r);attached->connection=++state.connectionCounter;
            int s=state.core.attachWsTicket(d["ticket"],attached->fd,attached->connection,millis(),&replacedFd);
            if(s>=0) {accepted=true;JsonDocument auth;auth["type"]="AUTH_OK";auth["server_ms"]=millis();out(attached->fd,attached->connection,auth);}
        }
        if(!accepted) {delete attached;return ESP_FAIL;}
        if(replacedFd>=0) {
            // Stop two tabs sharing one cookie from reconnecting over each other.
            uint8_t reason[]={0x0f,0xa1}; // Private close code 4001, network byte order.
            httpd_ws_frame_t close{};close.final=true;close.type=HTTPD_WS_TYPE_CLOSE;
            close.payload=reason;close.len=sizeof(reason);
            httpd_ws_send_frame_async(state.http,replacedFd,&close);
            httpd_sess_trigger_close(state.http,replacedFd);
        }
        r->sess_ctx=attached;r->free_ctx=freeSocket;return ESP_OK;
    }
    message.fd=ctx->fd;message.connection=ctx->connection;
    bool urgent=same(action,"STOP")||same(action,"LOCK")||same(action,"STOP_ALL")||same(action,"DEMO_STOP")||same(action,"RELEASE")||same(action,"LOGOUT");
    if(xQueueSend(urgent?state.urgent:state.inbound,&message,0)!=pdTRUE) {
        // Closing a flooding socket releases its robot and requests STOP; local robot watchdog still applies.
        Guard g;++state.queueDrops;state.core.disconnected(ctx->fd,ctx->connection);return ESP_FAIL;
    }
    return ESP_OK;
}
inline void processMessage(const Inbound& message,uint32_t now) {
    int s=socketSession(message.fd,message.connection);if(s<0)return;
    auto& session=state.core.sessions[s];
    if(!state.core.live(s,now)) {state.core.disconnected(message.fd,message.connection);return;}
    JsonDocument d;
    if(deserializeJson(d,message.body,DeserializationOption::NestingLimit(2))||!d["version"].is<unsigned>()||d["version"].as<unsigned>()!=1||
        !d["sequence"].is<uint32_t>()||!d["at_ms"].is<uint32_t>()||!d["action"].is<const char*>())return;
    uint32_t request=d["sequence"];int32_t age=int32_t(now-d["at_ms"].as<uint32_t>());
    if(!request||!bfcs::newer(request,session.browserSequence)) {reply(s,"REPLAYED_SEQUENCE",request,now);return;}
    if(age< -50||age>250||bfcs::elapsed(now,message.received,200)) {reply(s,"EXPIRED_COMMAND",request,now);return;}
    session.browserSequence=request;
    const char* action=d["action"];bool admin=session.user==0;
    if(same(action,"PING")) {
        session.lastHeartbeat=now;
        JsonDocument pong;pong["type"]="PONG";pong["server_ms"]=now;pong["request"]=request;
        out(session.fd,session.connection,pong);return;
    }
    if(same(action,"ACTIVITY")) {state.core.activity(s,now);return;}
    if(state.updating.load()) {reply(s,"UPDATE_IN_PROGRESS",request,now);return;}
    if(session.idleExpired) {reply(s,"SESSION_IDLE",request,now);return;}
    if(same(action,"DEMO_TEST_START")) {reply(s,startDemoTest(s,d,now),request,now);return;}
    if(same(action,"DEMO_START")) {reply(s,startDemo(s,d,now),request,now);return;}
    if(same(action,"DEMO_STOP")) {
        if(!admin){reply(s,"ADMIN_REQUIRED",request,now);return;}
        demo.stop(now);reply(s,"STOP_REQUESTED",request,now);return;
    }
    if(same(action,"LOGOUT")) {state.core.revoke(s);return;}
    if(same(action,"STOP_ALL")) {
        if(!admin) {reply(s,"ADMIN_REQUIRED",request,now);return;}
        demo.stop(now);
        for(int r=0;r<4;++r) {state.core.release(r);}
        state.core.log(now,"Administrator requested STOP ALL");reply(s,"STOP_REQUESTED",request,now);return;
    }
    if(demo.active()) {
        if(same(action,"STOP")&&admin){demo.stop(now);reply(s,"STOP_REQUESTED",request,now);}
        else reply(s,"DEMO_ACTIVE",request,now);
        return;
    }
    int r=bfcs::robotIndex(d["robot_id"]|"");
    if(r<0) {reply(s,"INVALID_ROBOT",request,now);return;}
    const char* result="INVALID_COMMAND";
    if(same(action,"CLAIM")) {
        int target=s;
        if(d["session_id"].is<int>()) {
            if(!admin) {reply(s,"ADMIN_REQUIRED",request,now);return;}
            target=d["session_id"];
        }
        result=state.core.claim(target,r,now);
        if(same(result,"OK"))state.core.log(now,"Exclusive robot ownership assigned");
    } else if(same(action,"RELEASE")) {
        result=state.core.releaseBy(s,r,now);
        if(same(result,"STOP_REQUESTED"))state.core.log(now,"Robot ownership released");
    } else if(same(action,"LOCK")||same(action,"UNLOCK")) {
        result=state.core.setLocked(s,r,same(action,"LOCK"),now);
    } else if(same(action,"STOP")) {
        if(admin||state.core.robots[r].owner==s) {state.core.robots[r].stopPending=true;result="STOP_REQUESTED";}
        else result="NOT_ROBOT_OWNER";
    } else if(same(action,"MOVE")||same(action,"DRIVE")||same(action,"MODE")||same(action,"EFFECT")||same(action,"ROUTINE")||same(action,"LEASE")) {
        result=state.core.authorize(s,r,now);
        if(same(result,"OK")) {
            bfcs::Command cmd;
            if(same(action,"MOVE")) {
                cmd.action=bfcs::Action::Move;
                if(!d["speed"].is<unsigned>()||d["speed"].as<unsigned>()<1||d["speed"].as<unsigned>()>bfcs::MaxSpeed||
                    !bfcs::directionFrom(d["direction"]|"",cmd.direction)) {reply(s,"INVALID_MOVE",request,now);return;}
                cmd.speed=d["speed"];
            } else if(same(action,"DRIVE")) {
                if(!state.core.robots[r].differential){reply(s,"FIRMWARE_UPDATE_REQUIRED",request,now);return;}
                cmd.action=bfcs::Action::Drive;
                if(!d["left"].is<int>()||!d["right"].is<int>()||d["left"].as<int>() < -bfcs::MaxSpeed||d["left"].as<int>() > bfcs::MaxSpeed||
                   d["right"].as<int>() < -bfcs::MaxSpeed||d["right"].as<int>() > bfcs::MaxSpeed){reply(s,"INVALID_MOVE",request,now);return;}
                cmd.left=d["left"];cmd.right=d["right"];
            } else if(same(action,"MODE")) {
                cmd.action=bfcs::Action::Mode;
                if(!bfcs::parseMode(d,cmd)){reply(s,"INVALID_MODE",request,now);return;}
                if(!(state.core.robots[r].modes&(1u<<(unsigned(cmd.mode)-1)))){reply(s,"FIRMWARE_UPDATE_REQUIRED",request,now);return;}
            } else if(same(action,"EFFECT")) {
                cmd.action=bfcs::Action::Effect;
                if(!bfcs::parseEffect(d,cmd)){reply(s,"INVALID_EFFECT",request,now);return;}
                if(!(state.core.robots[r].effects&(1u<<unsigned(cmd.effect)))){reply(s,"FIRMWARE_UPDATE_REQUIRED",request,now);return;}
            } else if(same(action,"ROUTINE")) {
                cmd.action=bfcs::Action::Routine;
                if(!d["routine"].is<unsigned>()||d["routine"].as<unsigned>()<1||d["routine"].as<unsigned>()>6||
                    !(state.core.robots[r].routines&(1u<<(d["routine"].as<unsigned>()-1)))) {reply(s,"UNSUPPORTED_ROUTINE",request,now);return;}
                cmd.routine=d["routine"];
            } else cmd.action=bfcs::Action::Lease;
            result=router.command(r,cmd,now,cmd.action==bfcs::Action::Routine||cmd.action==bfcs::Action::Mode||cmd.action==bfcs::Action::Effect)?"ROUTED":"ROUTING_FAILED";
            if(same(result,"ROUTED")&&cmd.action!=bfcs::Action::Lease)state.core.activity(s,now);
        }
    }
    // High-rate movement is acknowledged at the robot and visible in fleet telemetry.
    if((!same(action,"MOVE")&&!same(action,"DRIVE")&&!same(action,"LEASE"))||!same(result,"ROUTED"))reply(s,result,request,now,r);
}
}
