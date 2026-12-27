#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/WebServerManager.h"
#pragma once
#include "AuthenticationManager.h"
#include "WebSocketManager.h"
#include "WebAssets.h"
#include "FleetTelemetry.h"
#include "FirmwareUpdateManager.h"
namespace gateway {
struct SendWork { TelemetryOutbound* message; SemaphoreHandle_t done; };
inline void cleanupSockets(void*) {
    int clients[CONFIG_LWIP_MAX_SOCKETS];size_t count=CONFIG_LWIP_MAX_SOCKETS;
    if(httpd_get_client_list(state.http,&count,clients)!=ESP_OK)return;
    for(size_t i=0;i<count;++i) {
        auto* context=static_cast<SocketContext*>(httpd_sess_get_ctx(state.http,clients[i]));
        if(!context)continue;
        bool active;
        {Guard guard;active=state.core.live(socketSession(context->fd,context->connection),millis());}
        if(!active)httpd_sess_trigger_close(state.http,clients[i]);
    }
}
inline void transmitWork(void* arg) {
    auto* work=static_cast<SendWork*>(arg);auto& m=*work->message;
    bool valid=false;
    {Guard g;int s=socketSession(m.fd,m.connection);valid=s>=0&&state.core.live(s,millis());}
    if(valid&&httpd_ws_get_fd_info(state.http,m.fd)==HTTPD_WS_CLIENT_WEBSOCKET) {
        httpd_ws_frame_t frame{};frame.final=true;frame.type=HTTPD_WS_TYPE_TEXT;frame.payload=reinterpret_cast<uint8_t*>(m.data);frame.len=m.size;
        if(httpd_ws_send_frame_async(state.http,m.fd,&frame)!=ESP_OK)httpd_sess_trigger_close(state.http,m.fd);
    }
    xSemaphoreGive(work->done);
}
inline void transmitWorker(void*) {
    // HTTP sends and work-queue waits never occur in the UDP/safety router task.
    static TelemetryOutbound message;SendWork work{&message,xSemaphoreCreateBinary()};
    Outbound response;
    if(!work.done) {state.fault=true;vTaskDelete(nullptr);return;}
    for(;;) {
        // Drain small responses first, then a fleet update. Never wait on the
        // network in the UDP/router task.
        bool haveMessage=xQueueReceive(state.outbound,&response,pdMS_TO_TICKS(10))==pdTRUE;
        if(haveMessage) {
            message.fd=response.fd;message.connection=response.connection;message.size=response.size;
            memcpy(message.data,response.data,response.size);
        } else haveMessage=xQueueReceive(state.telemetry,&message,0)==pdTRUE;
        if(haveMessage&&httpd_queue_work(state.http,transmitWork,&work)==ESP_OK)xSemaphoreTake(work.done,portMAX_DELAY);
        static uint32_t lastCleanup=0;
        if(bfcs::elapsed(millis(),lastCleanup,250)) {
            lastCleanup=millis();httpd_queue_work(state.http,cleanupSockets,nullptr);
        }
    }
}
inline esp_err_t assetHandler(httpd_req_t* r) {
    const uint8_t* data=nullptr;size_t size=0;const char* type="text/html; charset=utf-8";bool compressed=true;
    if(same(r->uri,"/")||same(r->uri,"/index.html")) {data=assets::Index;size=assets::IndexSize;}
    else if(same(r->uri,"/app.js")) {data=assets::Script;size=assets::ScriptSize;type="text/javascript; charset=utf-8";}
    else if(same(r->uri,"/style.css")) {data=assets::Style;size=assets::StyleSize;type="text/css; charset=utf-8";}
    else if(same(r->uri,"/midi.js")) {data=assets::Midi;size=assets::MidiSize;type="text/javascript; charset=utf-8";}
    else if(same(r->uri,"/ota.js")) {data=assets::Ota;size=assets::OtaSize;type="text/javascript; charset=utf-8";}
    else if(same(r->uri,"/assets/music/thriller.mid")) {data=assets::Thriller;size=assets::ThrillerSize;type="audio/midi";}
    else if(same(r->uri,"/i18n.js")) {data=assets::I18n;size=assets::I18nSize;type="text/javascript; charset=utf-8";}
    else if(same(r->uri,"/assets/xjtlu-navy.webp")) {data=assets::LogoNavy;size=assets::LogoNavySize;type="image/webp";compressed=false;}
    else if(same(r->uri,"/assets/xjtlu-white.webp")) {data=assets::LogoWhite;size=assets::LogoWhiteSize;type="image/webp";compressed=false;}
    else if(same(r->uri,"/assets/beetlebot.webp")) {data=assets::Robot;size=assets::RobotSize;type="image/webp";compressed=false;}
    else if(same(r->uri,"/assets/control-qr.svg")) {data=assets::Qr;size=assets::QrSize;type="image/svg+xml";}
    else return httpd_resp_send_err(r,HTTPD_404_NOT_FOUND,"Not found");
    headers(r);httpd_resp_set_type(r,type);if(compressed)httpd_resp_set_hdr(r,"Content-Encoding","gzip");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'self'; connect-src 'self' ws://192.168.4.1; script-src 'self'; style-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
    // Chunked flash assets bound per-send memory; server task is separate from routing.
    for(size_t offset=0;offset<size;offset+=1024) {
        size_t n=size-offset;if(n>1024)n=1024;
        if(httpd_resp_send_chunk(r,reinterpret_cast<const char*>(data+offset),n)!=ESP_OK)return ESP_FAIL;
    }
    return httpd_resp_send_chunk(r,nullptr,0);
}
inline esp_err_t meHandler(httpd_req_t* r) {
    // Session discovery is public; absence of a session is an ordinary login-page state.
    // Login failures and every protected action retain their authorization checks.
    char token[65];bool hasToken=cookieToken(r,token);
    JsonDocument d;
    bool authorized=false;
    char ticket[33];bfcs::randomHex(ticket,16);
    {Guard g;int s=hasToken?state.core.findToken(token,millis()):-1;
        if(s>=0) {authorized=true;int user=state.core.sessions[s].user;d["user"]=state.core.sessionName(s);d["session_id"]=s;d["role"]=user==0?"ADMIN":"OPERATOR";d["server_ms"]=millis();
            if(state.core.issueWsTicket(s,ticket,millis()))d["ws_ticket"]=ticket;}}
    d["authenticated"]=authorized;
    char body[224];serializeJson(d,body,sizeof(body));headers(r);httpd_resp_set_type(r,"application/json");return httpd_resp_sendstr(r,body);
}
inline esp_err_t publicFleetHandler(httpd_req_t* r) {
    JsonDocument d;{Guard g;publicFleet(d,millis());}
    // Only HTTPD uses this bounded scratch buffer; no socket I/O under state lock.
    static char body[4096];
    if(measureJson(d)>=sizeof(body))return response(r,"503 Service Unavailable","TELEMETRY_BUSY");
    const size_t n=serializeJson(d,body,sizeof(body));
    headers(r);httpd_resp_set_type(r,"application/json");return httpd_resp_send(r,body,n);
}
inline bool startWeb() {
    authQueue=xQueueCreate(2,sizeof(AuthJob));if(!authQueue)return false;
    // PBKDF2 is CPU intensive. At idle priority the preemptive/time-sliced
    // scheduler also runs IDLE0, which feeds the task watchdog. HTTPD/UDP keep
    // their higher priorities; do not weaken the password KDF or disable WDT.
    if(xTaskCreatePinnedToCore(authWorker,"bfcs-auth",6144,nullptr,tskIDLE_PRIORITY,nullptr,0)!=pdPASS)return false;
    httpd_config_t config=HTTPD_DEFAULT_CONFIG();
    config.stack_size=12288;config.core_id=0;config.max_open_sockets=11;config.max_uri_handlers=20;
    config.recv_wait_timeout=1;config.send_wait_timeout=1;config.lru_purge_enable=true;
    config.max_req_hdr_len=1024;config.max_uri_len=64;
    if(httpd_start(&state.http,&config)!=ESP_OK)return false;
    struct Route { const char* path; httpd_method_t method; esp_err_t (*handler)(httpd_req_t*); bool websocket=false; };
    const Route routes[] = {
        {"/",HTTP_GET,assetHandler}, {"/index.html",HTTP_GET,assetHandler},
        {"/app.js",HTTP_GET,assetHandler}, {"/midi.js",HTTP_GET,assetHandler}, {"/assets/music/thriller.mid",HTTP_GET,assetHandler}, {"/style.css",HTTP_GET,assetHandler},
        {"/i18n.js",HTTP_GET,assetHandler},
        {"/assets/xjtlu-navy.webp",HTTP_GET,assetHandler},
        {"/assets/xjtlu-white.webp",HTTP_GET,assetHandler},
        {"/assets/beetlebot.webp",HTTP_GET,assetHandler},
        {"/assets/control-qr.svg",HTTP_GET,assetHandler},
        {"/api/me",HTTP_GET,meHandler}, {"/api/fleet",HTTP_GET,publicFleetHandler},
        {"/api/session",HTTP_POST,visitorSessionHandler}, {"/api/logout",HTTP_POST,logoutHandler},
        {"/api/login",HTTP_POST,authHandler}, {"/api/accounts",HTTP_POST,authHandler},
        {"/api/firmware",HTTP_POST,firmwareUploadHandler},
        {"/ota.js",HTTP_GET,assetHandler},
        {"/ws",HTTP_GET,websocketHandler,true}
    };
    for (const auto& route : routes) {
        httpd_uri_t uri{};uri.uri=route.path;uri.method=route.method;
        uri.handler=route.handler;uri.is_websocket=route.websocket;
        if(httpd_register_uri_handler(state.http,&uri)!=ESP_OK)return false;
    }
    return xTaskCreatePinnedToCore(transmitWorker,"bfcs-ws-tx",4096,nullptr,2,nullptr,0)==pdPASS;
}
}
