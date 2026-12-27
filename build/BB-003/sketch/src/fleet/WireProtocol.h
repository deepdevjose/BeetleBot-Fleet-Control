#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/WireProtocol.h"
#pragma once
#include <ArduinoJson.h>
#include <mbedtls/md.h>
#include <esp_system.h>
#include "FleetCore.h"

namespace bfcs {
inline bool fromHex(const char* s, uint8_t* out, size_t n) {
    if (!s || strlen(s)!=n*2) return false;
    for (size_t i=0;i<n;++i) {
        unsigned v=0;
        for (int j=0;j<2;++j) {
            char c=s[i*2+j]; unsigned d;
            if (c>='0'&&c<='9') d=c-'0'; else if (c>='a'&&c<='f') d=c-'a'+10; else return false;
            v=v*16+d;
        }
        out[i]=v;
    }
    return true;
}
inline void toHex(const uint8_t* in,size_t n,char* out) {
    constexpr char digits[]="0123456789abcdef";
    for (size_t i=0;i<n;++i) { out[2*i]=digits[in[i]>>4]; out[2*i+1]=digits[in[i]&15]; }
    out[2*n]=0;
}
inline void randomHex(char* out,size_t bytes) {
    uint8_t data[32]; if (bytes>32) bytes=32;
    esp_fill_random(data,bytes); toHex(data,bytes,out);
}
inline bool constantEqual(const uint8_t* a,const uint8_t* b,size_t size) {
    volatile uint8_t d=0; for(size_t i=0;i<size;++i) d |= a[i]^b[i]; return d==0;
}
inline bool hmac(const char* key,const char* body,uint8_t out[32]) {
    uint8_t bin[32]; if (!fromHex(key,bin,32)) return false;
    return mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),bin,32,
        reinterpret_cast<const uint8_t*>(body),strlen(body),out)==0;
}
// HMAC covers the exact UTF-8 body, including every command and deadline field.
inline size_t encode(JsonDocument& body,const char* key,char out[WireLimit]) {
    char raw[BodyLimit]; size_t n=measureJson(body);
    if (n>=sizeof(raw)) return 0;
    serializeJson(body,raw,sizeof(raw));
    uint8_t digest[32]; char hex[65]; if (!hmac(key,raw,digest)) return 0;
    toHex(digest,32,hex);
    JsonDocument envelope; envelope["body"]=raw; envelope["mac"]=hex;
    if (measureJson(envelope)>=WireLimit) return 0;
    return serializeJson(envelope,out,WireLimit);
}
inline bool decode(const char* packet,size_t length,const char* key,JsonDocument& body) {
    if (!length || length>=WireLimit) return false;
    JsonDocument envelope;
    if (deserializeJson(envelope,packet,length,DeserializationOption::NestingLimit(2))) return false;
    if (!envelope["body"].is<const char*>() || !envelope["mac"].is<const char*>()) return false;
    const char* raw=envelope["body"];
    if (strlen(raw)>=BodyLimit) return false;
    uint8_t received[32], expected[32];
    if (!fromHex(envelope["mac"],received,32)||!hmac(key,raw,expected)||!constantEqual(received,expected,32)) return false;
    if (deserializeJson(body,raw,DeserializationOption::NestingLimit(3))) return false;
    return body["version"].is<unsigned>() && body["version"].as<unsigned>()==1;
}
inline bool hexNonce(const char* s) { uint8_t b[8]; return fromHex(s,b,8); }
inline bool parseMode(JsonDocument& d,Command& c){
    if(!modeFrom(d["mode"]|"",c.mode)||!d["speed"].is<unsigned>()||d["speed"].as<unsigned>()<20||d["speed"].as<unsigned>()>MaxSpeed||
       !d["threshold"].is<unsigned>()||d["threshold"].as<unsigned>()>4095)return false;
    c.speed=d["speed"];c.threshold=d["threshold"];return true;
}
inline bool parseEffect(JsonDocument& d,Command& c){
    if(!effectFrom(d["effect"]|"",c.effect)||!d["value"].is<int32_t>())return false;
    c.value=d["value"];
    if(!d["duration_ms"].isNull()){
        if(!d["duration_ms"].is<unsigned>()||d["duration_ms"].as<unsigned>()>1000)return false;
        c.duration=d["duration_ms"];
    }
    if(!validEffect(c.effect,c.value,c.duration))return false;
    if(c.effect==Effect::MidiChunk){
        if(!fromHex(d["notes"]|"",c.notes,c.duration*4))return false;
        for(unsigned i=0;i<c.duration;++i){
            auto* p=c.notes+i*4;unsigned hz=(p[0]<<8)|p[1],ms=(p[2]<<8)|p[3];
            if((hz&&(hz<100||hz>3000))||ms<10||ms>10000)return false;
        }
    }
    return c.effect!=Effect::Matrix||fromHex(d["pixels"]|"",c.pixels,8);
}
inline bool parseSensors(JsonVariantConst v,SensorSnapshot& s,uint32_t now){
    if(!v.is<JsonObjectConst>()||!v["ready"].is<bool>()||!v["ok"].is<bool>()||!v["ll"].is<bool>()||!v["lr"].is<bool>()||
       !v["cm"].is<unsigned>()||v["cm"].as<unsigned>()>400||!v["age"].is<uint32_t>()||
       !v["angle"].is<int>()||v["angle"].as<int>()< -45||v["angle"].as<int>()>45||
       !v["al"].is<unsigned>()||v["al"].as<unsigned>()>4095||!v["ar"].is<unsigned>()||v["ar"].as<unsigned>()>4095)return false;
    if(v["ok"].as<bool>()&&(v["cm"].as<unsigned>()<2||v["age"].as<uint32_t>()>=250))return false;
    if(!v["hs"].isNull()&&!v["hs"].is<bool>())return false;
    s.headSettled=v["hs"]|true;
    if(v["ok"].as<bool>()&&!s.headSettled)return false;
    s.ready=v["ready"];s.distanceValid=v["ok"];s.cm=v["cm"];s.distanceAt=now-v["age"].as<uint32_t>();s.sampledAt=now;
    s.angle=v["angle"];s.lightLeft=v["al"];s.lightRight=v["ar"];s.lineLeft=v["ll"];s.lineRight=v["lr"];return true;
}
inline bool parseCommand(JsonDocument& d, Command& c) {
    if (!d["sequence"].is<uint32_t>() || !d["deadline_ms"].is<uint32_t>() ||
        !d["ttl_ms"].is<unsigned>() || d["ttl_ms"].as<unsigned>()>MaxTtlMs ||
        d["ttl_ms"].as<unsigned>()<50) return false;
    c.sequence=d["sequence"]; c.deadline=d["deadline_ms"]; c.ttl=d["ttl_ms"];
    const char* cmd=d["command"] | "";
    if (!strcmp(cmd,"STOP")) {
        c.action=Action::Stop;
        if(!d["farewell"].isNull()&&!d["farewell"].is<bool>())return false;
        c.farewell=d["farewell"]|false;
        if(!d["demo_arm"].isNull()&&!d["demo_arm"].is<bool>())return false;
        c.demoArm=d["demo_arm"]|false;
    }
    else if (!strcmp(cmd,"MOVE")) {
        c.action=Action::Move;
        if (!d["speed"].is<unsigned>() || d["speed"].as<unsigned>()<1 || d["speed"].as<unsigned>()>MaxSpeed ||
            !directionFrom(d["direction"] | "",c.direction)) return false;
        c.speed=d["speed"];
    } else if (!strcmp(cmd,"DRIVE")) {
        c.action=Action::Drive;
        if(!d["left"].is<int>()||!d["right"].is<int>()||d["left"].as<int>() < -MaxSpeed||d["left"].as<int>() > MaxSpeed||
           d["right"].as<int>() < -MaxSpeed||d["right"].as<int>() > MaxSpeed)return false;
        c.left=d["left"];c.right=d["right"];
    } else if (!strcmp(cmd,"MODE")) {c.action=Action::Mode;if(!parseMode(d,c))return false;
    } else if (!strcmp(cmd,"EFFECT")) {c.action=Action::Effect;if(!parseEffect(d,c))return false;
    } else if (!strcmp(cmd,"ROUTINE")) {
        c.action=Action::Routine;
        if (!d["routine"].is<unsigned>() || d["routine"].as<unsigned>()<1 || d["routine"].as<unsigned>()>6) return false;
        c.routine=d["routine"];
    } else if (!strcmp(cmd,"LEASE")) c.action=Action::Lease;
    else return false;
    return true;
}
}
