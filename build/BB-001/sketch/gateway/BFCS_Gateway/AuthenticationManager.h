#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/AuthenticationManager.h"
#pragma once
#include <Preferences.h>
#include <mbedtls/pkcs5.h>
#include <lwip/sockets.h>
#include "GatewayState.h"

namespace gateway {
struct AuthJob { httpd_req_t* req = nullptr; char password[65] = {}; };
QueueHandle_t authQueue=nullptr;
struct RateEntry { uint32_t ip=0, since=0; uint8_t count=0; };
RateEntry rate[16]; uint32_t globalSince=0; uint8_t globalCount=0;
inline bool allowLogin(uint32_t ip,uint32_t now) {
    // Only HTTP server task accesses the limiter. Attempts, not just failures, count.
    if(bfcs::elapsed(now,globalSince,60000)) { globalSince=now;globalCount=0; }
    if(globalCount>=20) return false;
    ++globalCount;
    int slot=-1;
    for(int i=0;i<16;++i) if(rate[i].ip==ip) {slot=i;break;}
    if(slot<0) for(int i=0;i<16;++i) if(!rate[i].ip||bfcs::elapsed(now,rate[i].since,60000)) {slot=i;break;}
    if(slot<0) return false;
    auto& r=rate[slot];
    if(r.ip!=ip||bfcs::elapsed(now,r.since,60000)) {r.ip=ip;r.since=now;r.count=0;}
    if(r.count>=5) return false;
    ++r.count;return true;
}
inline void headers(httpd_req_t* r) {
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Referrer-Policy","no-referrer");
}
inline esp_err_t response(httpd_req_t* r,const char* status,const char* result) {
    headers(r);httpd_resp_set_status(r,status);httpd_resp_set_type(r,"application/json");
    char buf[160];snprintf(buf,sizeof(buf),"{\"result\":\"%s\"}",result);
    return httpd_resp_sendstr(r,buf);
}
inline bool cookieToken(httpd_req_t* r,char out[65]) {
    char cookie[256];size_t n=httpd_req_get_hdr_value_len(r,"Cookie");
    if(!n||n>=sizeof(cookie)||httpd_req_get_hdr_value_str(r,"Cookie",cookie,sizeof(cookie))!=ESP_OK) return false;
    const char* p=cookie;
    while(*p) {
        while(*p==' '||*p==';') ++p;
        const char* end=strchr(p,';');size_t len=end?size_t(end-p):strlen(p);
        if(len==69&&!memcmp(p,"bfcs=",5)) {memcpy(out,p+5,64);out[64]=0;uint8_t bin[32];return bfcs::fromHex(out,bin,32);}
        if(!end)break;p=end+1;
    }
    return false;
}
inline bool sameOrigin(httpd_req_t* r) {
    char origin[64],host[48];
    if(httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK ||
       (!same(host,"192.168.4.1")&&!same(host,"192.168.4.1:80"))) return false;
    if(httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof(origin))!=ESP_OK) return false;
    return same(origin,"http://192.168.4.1")||same(origin,"http://192.168.4.1:80");
}
inline bool readBody(httpd_req_t* r,char* buf,size_t cap) {
    if(r->content_len<=0||r->content_len>=cap) return false;
    size_t got=0;
    while(got<r->content_len) {int n=httpd_req_recv(r,buf+got,r->content_len-got);if(n<=0)return false;got+=n;}
    buf[got]=0;return true;
}
inline bool kdf(const char* password,const uint8_t salt[16],uint8_t hash[32]) {
    return mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,
        reinterpret_cast<const uint8_t*>(password),strlen(password),salt,16,
        provision::KdfIterations,32,hash)==0;
}
inline bool validJsonRequest(httpd_req_t* request) {
    char contentType[64], marker[8];
    return sameOrigin(request) &&
        httpd_req_get_hdr_value_str(request, "Content-Type", contentType, sizeof(contentType)) == ESP_OK &&
        same(contentType, "application/json") &&
        httpd_req_get_hdr_value_str(request, "X-BFCS", marker, sizeof(marker)) == ESP_OK && same(marker, "1");
}

inline esp_err_t sessionResponse(httpd_req_t* request, int index, const char* token = nullptr) {
    // HTTPD retains header pointers until send, so cookie storage lives through the response.
    char cookie[160];
    if (token) {
        snprintf(cookie,sizeof(cookie),"bfcs=%s; HttpOnly; SameSite=Strict; Path=/; Max-Age=1800",token);
        httpd_resp_set_hdr(request,"Set-Cookie",cookie);
    }
    JsonDocument document;
    {
        Guard guard;
        const auto& session = state.core.sessions[index];
        document["authenticated"] = true;
        document["user"] = session.name;
        document["role"] = session.user == 0 ? "ADMIN" : "OPERATOR";
        document["session_id"] = index;
        document["server_ms"] = millis();
    }
    char body[224];
    serializeJson(document, body, sizeof(body));
    headers(request);
    httpd_resp_set_type(request, "application/json");
    return httpd_resp_sendstr(request, body);
}

inline esp_err_t visitorSessionHandler(httpd_req_t* request) {
    if (!validJsonRequest(request)) return response(request, "403 Forbidden", "ORIGIN_REJECTED");
    char body[32];
    JsonDocument document;
    if (!readBody(request, body, sizeof(body)) || deserializeJson(document, body)) {
        return response(request, "400 Bad Request", "INVALID_JSON");
    }
    char token[65];
    const bool hasCookie = cookieToken(request, token);
    int session = -1;
    bool blocked = false;
    {
        Guard guard;
        if (hasCookie) session = state.core.findToken(token, millis(), true);
        if (session >= 0) blocked = !state.core.sessions[session].enabled;
    }
    if (blocked) return response(request, "403 Forbidden", "DEVICE_BLOCKED");
    const bool created = session < 0;
    if (created) {
        bfcs::randomHex(token, 32);
        { Guard guard; session = state.core.newVisitorSession(token, millis()); }
        if (session < 0) return response(request, "503 Service Unavailable", "SESSION_CAPACITY");
    }
    return sessionResponse(request, session, created ? token : nullptr);
}

inline esp_err_t logoutHandler(httpd_req_t* request) {
    if (!validJsonRequest(request)) return response(request,"403 Forbidden","INVALID_HEADERS");
    char body[32];
    if (!readBody(request,body,sizeof(body))) return response(request,"400 Bad Request","INVALID_JSON");
    char token[65];
    if (cookieToken(request,token)) {
        Guard guard;
        const int session=state.core.findToken(token,millis(),true);
        if (session>=0) state.core.revoke(session);
    }
    httpd_resp_set_hdr(request,"Set-Cookie","bfcs=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0");
    return response(request,"200 OK","OK");
}

inline bool initAccounts() {
    return bfcs::fromHex(provision::Accounts[0].salt, state.accounts[0].salt, 16) &&
        bfcs::fromHex(provision::Accounts[0].hash, state.accounts[0].hash, 32);
}

inline void authWorker(void*) {
    AuthJob job;
    for (;;) {
        if (xQueueReceive(authQueue, &job, portMAX_DELAY) != pdTRUE) continue;
        const uint32_t started = millis();
        uint8_t hash[32] = {};
        const bool valid = kdf(job.password, state.accounts[0].salt, hash) &&
            bfcs::constantEqual(hash, state.accounts[0].hash, sizeof(hash));
        memset(job.password, 0, sizeof(job.password));
        memset(hash, 0, sizeof(hash));
        int session = -1;
        char token[65];
        bfcs::randomHex(token, 32);
        if (valid) {
            Guard guard;
            session = state.core.newSession(0, token, millis());
            if (session >= 0) state.core.log(millis(), "Administrator signed in");
        }
        if (session >= 0) {
            sessionResponse(job.req, session, token);
        } else {
            response(job.req, valid ? "503 Service Unavailable" : "401 Unauthorized",
                valid ? "SESSION_CAPACITY" : "INVALID_CREDENTIALS");
        }
        Serial.printf("[AUTH] Admin login %s after %lu ms.\n", session >= 0 ? "accepted" : "rejected",
            static_cast<unsigned long>(millis() - started));
        memset(token, 0, sizeof(token));
        { Guard guard; state.authStack = uxTaskGetStackHighWaterMark(nullptr); }
        httpd_req_async_handler_complete(job.req);
        memset(&job, 0, sizeof(job));
    }
}

inline esp_err_t deviceAccessHandler(httpd_req_t* request) {
    char token[65], raw[256];
    JsonDocument document;
    if (!cookieToken(request, token)) return response(request, "403 Forbidden", "ADMIN_REQUIRED");
    if (!readBody(request, raw, sizeof(raw)) || deserializeJson(document, raw) ||
        !document["session_id"].is<int>() || !document["enabled"].is<bool>() || !document["user"].is<const char*>()) {
        return response(request, "400 Bad Request", "INVALID_ACCOUNT_UPDATE");
    }
    bool authorized = false, updated = false;
    {
        Guard guard;
        const int admin = state.core.findToken(token, millis());
        authorized = admin >= 0 && state.core.sessions[admin].user == 0;
        const int target = document["session_id"];
        if (authorized && same(state.core.sessionName(target), document["user"])) {
            updated = state.core.setSessionEnabled(target, document["enabled"]);
            if (updated) state.core.log(millis(), "Administrator changed device access");
        }
    }
    return response(request, updated ? "200 OK" : "403 Forbidden",
        updated ? "OK" : authorized ? "ACCOUNT_UPDATE_FAILED" : "ADMIN_REQUIRED");
}

inline esp_err_t authHandler(httpd_req_t* request) {
    if (!validJsonRequest(request)) return response(request, "403 Forbidden", "ORIGIN_REJECTED");
    if (same(request->uri, "/api/accounts")) return deviceAccessHandler(request);
    sockaddr_in peer{};
    socklen_t peerSize = sizeof(peer);
    getpeername(httpd_req_to_sockfd(request), reinterpret_cast<sockaddr*>(&peer), &peerSize);
    if (!allowLogin(peer.sin_addr.s_addr, millis())) return response(request, "429 Too Many Requests", "LOGIN_RATE_LIMIT");
    char raw[256];
    JsonDocument document;
    if (!readBody(request, raw, sizeof(raw)) || deserializeJson(document, raw)) return response(request, "400 Bad Request", "INVALID_JSON");
    if (!same(document["username"] | "", "admin")) return response(request, "401 Unauthorized", "INVALID_CREDENTIALS");
    if (!document["password"].is<const char*>()) return response(request, "400 Bad Request", "INVALID_PASSWORD");
    const char* password = document["password"];
    const size_t length = strlen(password);
    if (!length || length > 64) return response(request, "400 Bad Request", "INVALID_PASSWORD");
    AuthJob job;
    memcpy(job.password, password, length + 1);
    memset(raw, 0, sizeof(raw));
    if (uxQueueSpacesAvailable(authQueue) == 0) return response(request, "503 Service Unavailable", "AUTH_BUSY");
    if (httpd_req_async_handler_begin(request, &job.req) != ESP_OK) return ESP_FAIL;
    if (xQueueSend(authQueue, &job, 0) != pdTRUE) {
        response(job.req, "503 Service Unavailable", "AUTH_BUSY");
        httpd_req_async_handler_complete(job.req);
    }
    memset(job.password, 0, sizeof(job.password));
    return ESP_OK;
}
}
