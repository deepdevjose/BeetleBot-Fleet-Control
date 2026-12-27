#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/WiFi.h"
#pragma once
#include <string>
#include <cstdio>
#include <cstdint>
#include <arpa/inet.h>
#include "Arduino.h"
constexpr int WIFI_STA=1, WL_CONNECTED=3;
struct IPAddress {
    uint32_t value=0;
    IPAddress()=default;
    IPAddress(uint8_t a,uint8_t b,uint8_t c,uint8_t d){value=uint32_t(a)|(uint32_t(b)<<8)|(uint32_t(c)<<16)|(uint32_t(d)<<24);}
    explicit IPAddress(uint32_t v):value(v){}
    operator uint32_t()const{return value;}
    std::string toString()const{char buf[20];snprintf(buf,sizeof(buf),"%u.%u.%u.%u",value&255,(value>>8)&255,(value>>16)&255,value>>24);return buf;}
    bool fromString(const char* s){return inet_pton(AF_INET,s,&value)==1;}
};
struct FakeWiFi {
    int connection=WL_CONNECTED;IPAddress ip=IPAddress(192,168,4,11);
    std::string joinedSSID,joinedPassword;bool joinedOpen=false;
    void persistent(bool){} void mode(int){} void setSleep(bool){} void setAutoReconnect(bool){} void setHostname(const char*){}
    void begin(const char* ssid,const char* password){joinedSSID=ssid;joinedOpen=password==nullptr;joinedPassword=password?password:"";}
    void reconnect(){} int status()const{return connection;}
    bool config(IPAddress address,IPAddress,IPAddress){ip=address;return true;}
    IPAddress localIP()const{return ip;}
    std::string macAddress()const{return "AA:BB:CC:DD:EE:01";}
};
inline FakeWiFi WiFi;
struct FakeESP {uint32_t getFreeHeap()const{return 100000;}uint32_t getMinFreeHeap()const{return 90000;}};
inline FakeESP ESP;
inline uint32_t uxTaskGetStackHighWaterMark(void*){return 4000;}
