#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/WiFiUdp.h"
#pragma once
#include <deque>
#include <vector>
#include <string>
#include <cstring>
#include "WiFi.h"
struct FakeDatagram {std::string data;IPAddress ip=IPAddress(192,168,4,1);uint16_t port=4210;};
inline std::deque<FakeDatagram> fakeIncoming;
inline std::vector<std::string> fakeOutgoing;
class WiFiUDP {
    FakeDatagram current;std::string outgoing;
public:
    bool begin(uint16_t){return true;}void stop(){}
    int parsePacket(){if(fakeIncoming.empty())return 0;current=fakeIncoming.front();fakeIncoming.pop_front();return current.data.size();}
    IPAddress remoteIP()const{return current.ip;}uint16_t remotePort()const{return current.port;}
    int read(char* out,size_t cap){size_t n=current.data.size();if(n>cap)n=cap;memcpy(out,current.data.data(),n);return n;}
    void clear(){current.data.clear();}
    bool beginPacket(IPAddress,uint16_t){outgoing.clear();return true;}
    void write(const uint8_t* data,size_t n){outgoing.append(reinterpret_cast<const char*>(data),n);}
    void endPacket(){fakeOutgoing.push_back(outgoing);}
};
