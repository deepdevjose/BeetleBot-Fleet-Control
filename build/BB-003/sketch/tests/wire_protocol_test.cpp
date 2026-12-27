#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/wire_protocol_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include "../src/fleet/WireProtocol.h"
int main(){
    const char* key="000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
    uint8_t digest[32];char hex[65];assert(bfcs::hmac(key,"test",digest));bfcs::toHex(digest,32,hex);
    // Cross-checked with Python hmac/hashlib: tests/run_fleet_tests.sh.
    std::cout<<"HMAC_VECTOR="<<hex<<"\n";
    JsonDocument d;d["version"]=1;d["type"]="COMMAND";d["robot_id"]="BB-001";d["sequence"]=42;
    d["deadline_ms"]=1200;d["ttl_ms"]=250;d["command"]="MOVE";d["direction"]="FORWARD";d["speed"]=160;
    char packet[bfcs::WireLimit];size_t n=bfcs::encode(d,key,packet);assert(n);
    JsonDocument decoded;assert(bfcs::decode(packet,n,key,decoded));bfcs::Command command;assert(bfcs::parseCommand(decoded,command));
    assert(command.speed==160&&command.sequence==42);
    char* change=strstr(packet,"160");assert(change);change[0]='0';assert(!bfcs::decode(packet,n,key,decoded));change[0]='1';
    assert(!bfcs::decode(packet,n,"ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",decoded));
    assert(!bfcs::decode(packet,n-2,key,decoded));assert(!bfcs::decode(packet,bfcs::WireLimit,key,decoded));
    for(const char* raw:{"{}","[]","{\"body\":4,\"mac\":false}","{","null"})assert(!bfcs::decode(raw,strlen(raw),key,decoded));
    d["version"]=2;n=bfcs::encode(d,key,packet);assert(!bfcs::decode(packet,n,key,decoded));d["version"]=1;
    const char* invalid[]={"-1","161","1.5","\"100\"","null","true"};
    for(auto value:invalid){JsonDocument v;deserializeJson(v,value);d["speed"]=v.as<JsonVariant>();assert(!bfcs::parseCommand(d,command));}
    d["speed"]=100;d["command"]="SHELL";assert(!bfcs::parseCommand(d,command));
    d["command"]="MOVE";d["direction"]="forward";assert(!bfcs::parseCommand(d,command));
    d["direction"]="FORWARD";d["ttl_ms"]=301;assert(!bfcs::parseCommand(d,command));
    d["command"]="DRIVE";d["ttl_ms"]=250;d["left"]=-160;d["right"]=80;
    n=bfcs::encode(d,key,packet);assert(bfcs::decode(packet,n,key,decoded));assert(bfcs::parseCommand(decoded,command));
    assert(command.action==bfcs::Action::Drive&&command.left==-160&&command.right==80);
    for(const char* value:{"161","-161","0.5","true","null","\"80\""}){JsonDocument v;deserializeJson(v,value);d["left"]=v.as<JsonVariant>();assert(!bfcs::parseCommand(d,command));}
    d["left"]=0;d["right"]=0;assert(bfcs::parseCommand(d,command));
    d["right"]=-161;assert(!bfcs::parseCommand(d,command));
    d.clear();d["sequence"]=10;d["ttl_ms"]=250;d["deadline_ms"]=1200;d["command"]="MODE";d["mode"]="LINE";d["speed"]=100;d["threshold"]=3000;
    assert(bfcs::parseCommand(d,command)&&command.action==bfcs::Action::Mode);d["mode"]="SHELL";assert(!bfcs::parseCommand(d,command));d["mode"]="LIGHT";d["threshold"]=4096;assert(!bfcs::parseCommand(d,command));
    d["threshold"]=3000;
    for(const char* retired:{"AVOID","FOLLOW"}){d["mode"]=retired;assert(!bfcs::parseCommand(d,command));}
    d["command"]="EFFECT";d["effect"]="ANIMATION";d["value"]=0x06336699;assert(bfcs::parseCommand(d,command));
    d["value"]=0x07336699;assert(!bfcs::parseCommand(d,command));
    d["effect"]="SOUND";d["value"]=9;assert(bfcs::parseCommand(d,command));d["value"]=10;assert(!bfcs::parseCommand(d,command));
    d["command"]="EFFECT";d["effect"]="SERVO";d["value"]=-45;assert(bfcs::parseCommand(d,command));d["value"]=-46;assert(!bfcs::parseCommand(d,command));
    d["effect"]="BEEP";d["value"]=440;d["duration_ms"]=1001;assert(!bfcs::parseCommand(d,command));d["duration_ms"]=200;assert(bfcs::parseCommand(d,command));
    d["effect"]="MATRIX";d["value"]=0;d["pixels"]="001824427e424200";assert(bfcs::parseCommand(d,command));assert(command.pixels[1]==0x18);d["pixels"]="short";assert(!bfcs::parseCommand(d,command));
    d["effect"]="MIDI_CHUNK";d["value"]=0;d["duration_ms"]=1;d["notes"]="01b80064";
    assert(bfcs::parseCommand(d,command)&&command.notes[0]==1&&command.notes[1]==184);
    d["duration_ms"]=17;assert(!bfcs::parseCommand(d,command));d["duration_ms"]=1;
    for(const char* notes:{"01b80000","00010064","0bb90064","01b8006","01B80064"}){d["notes"]=notes;assert(!bfcs::parseCommand(d,command));}
    d["notes"]=std::string(16*8,'0');d["duration_ms"]=16;assert(!bfcs::parseCommand(d,command));
    std::string packed;for(int i=0;i<16;++i)packed+="01b80064";d["notes"]=packed;
    assert(bfcs::parseCommand(d,command));d["version"]=1;assert(bfcs::encode(d,key,packet)>0);
    d["command"]="STOP";d["farewell"]=true;assert(bfcs::parseCommand(d,command)&&command.farewell);
    d["farewell"]=1;assert(!bfcs::parseCommand(d,command));d.remove("farewell");assert(bfcs::parseCommand(d,command)&&!command.farewell);
    JsonDocument readings;auto sensor=readings["s"].to<JsonObject>();sensor["ready"]=true;sensor["ok"]=true;sensor["cm"]=100;sensor["age"]=10;sensor["angle"]=0;sensor["ll"]=true;sensor["lr"]=false;sensor["al"]=4095;sensor["ar"]=0;
    bfcs::SensorSnapshot snapshot;assert(bfcs::parseSensors(sensor,snapshot,1000));sensor["al"]=4096;assert(!bfcs::parseSensors(sensor,snapshot,1000));sensor["al"]=4095;sensor["age"]=250;assert(!bfcs::parseSensors(sensor,snapshot,1000));
    sensor["age"]=10;sensor["hs"]=false;assert(!bfcs::parseSensors(sensor,snapshot,1000));
    sensor["ok"]=false;assert(bfcs::parseSensors(sensor,snapshot,1000)&&!snapshot.headSettled&&!snapshot.freshDistance(1000,0));
    sensor["hs"]=1;assert(!bfcs::parseSensors(sensor,snapshot,1000));
    sensor.remove("hs");sensor["ok"]=true;assert(bfcs::parseSensors(sensor,snapshot,1000)&&snapshot.headSettled);
    std::cout<<"Wire protocol: HMAC, tampering, wrong keys, truncation, version and strict numeric validation passed\n";
}
