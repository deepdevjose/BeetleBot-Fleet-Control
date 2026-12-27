#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/demo_test_protocol_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <utility>
#include "../src/fleet/DemoTestProtocol.h"

using namespace bfcs;

static JsonDocument validRequest(bool motion=true) {
    JsonDocument d;
    d["robot_id"]="BB-003";
    d["robot_mac"]="02:ab:CD:00:12:ef";
    d["step"]="PARTNER_HELLO";
    d["motion"]=motion;
    auto times=d["motion_ms"].to<JsonArray>();
    for(unsigned ms:{100u,6000u,201u,499u,1300u,2700u})times.add(ms);
    return d;
}

static bool sameRequest(const DemoTestRequest& a,const DemoTestRequest& b) {
    return a.robot==b.robot&&!memcmp(a.mac,b.mac,sizeof(a.mac))&&a.step==b.step&&
        a.config.motion==b.config.motion&&a.config.measured==b.config.measured&&
        !memcmp(a.config.leftMs,b.config.leftMs,sizeof(a.config.leftMs))&&
        !memcmp(a.config.rightMs,b.config.rightMs,sizeof(a.config.rightMs))&&
        !memcmp(a.config.left45Ms,b.config.left45Ms,sizeof(a.config.left45Ms))&&
        !memcmp(a.config.right45Ms,b.config.right45Ms,sizeof(a.config.right45Ms))&&
        !memcmp(a.config.reverseMs,b.config.reverseMs,sizeof(a.config.reverseMs))&&
        !memcmp(a.config.forwardMs,b.config.forwardMs,sizeof(a.config.forwardMs));
}

static DemoTestRequest seed() {
    auto d=validRequest();DemoTestRequest request;
    assert(!strcmp(parseDemoTestRequest(d,request),"OK"));
    return request;
}

static void reject(JsonDocument& d,const char* reason) {
    const auto before=seed();auto after=before;
    const char* result=parseDemoTestRequest(d,after);
    if(strcmp(result,reason)){std::string raw;serializeJson(d,raw);std::cerr<<"Expected "<<reason<<", received "<<result<<" for "<<raw<<"\n";}
    assert(!strcmp(result,reason));
    assert(sameRequest(before,after)); // Failure at any field is atomic.
}

static JsonDocument value(const char* json) {
    JsonDocument d;assert(!deserializeJson(d,json));return d;
}

int main() {
    {
        auto d=validRequest();DemoTestRequest r;
        assert(!strcmp(parseDemoTestRequest(d,r),"OK"));
        assert(r.robot==2&&!strcmp(r.mac,"02:ab:CD:00:12:ef"));
        assert(r.config.motion&&r.config.measured);
        assert(r.config.leftMs[2]==100&&r.config.rightMs[2]==6000);
        assert(r.config.left45Ms[2]==201&&r.config.right45Ms[2]==499);
        assert(r.config.reverseMs[2]==1300&&r.config.forwardMs[2]==2700);
        for(int i:{0,1,3})assert(!r.config.leftMs[i]&&!r.config.rightMs[i]&&!r.config.left45Ms[i]&&!r.config.right45Ms[i]);
    }
    const char* steps[]={"REVERSE","PARTNERS","PARTNER_HELLO","FRONT","AUDIENCE_HELLO","SOLO","HOME","ANIMATIONS","SEQUENCE","LEFT_45","RIGHT_45","LEFT_90","RIGHT_90"};
    for(const char* step:steps)for(const char* id:{"BB-001","BB-002","BB-003","BB-004"}) {
        auto d=validRequest(strcmp(step,"ANIMATIONS")!=0);d["step"]=step;d["robot_id"]=id;
        DemoTestRequest r;assert(!strcmp(parseDemoTestRequest(d,r),"OK"));
        assert(r.robot==id[5]-'1');
        if(!strcmp(step,"ANIMATIONS"))assert(!r.config.motion&&!r.config.measured);
    }
    {
        auto d=validRequest(false);d.remove("motion_ms");DemoTestRequest r;
        assert(!strcmp(parseDemoTestRequest(d,r),"OK")&&!r.config.motion&&!r.config.measured);
        d["motion_ms"]=true;assert(!strcmp(parseDemoTestRequest(d,r),"OK")&&!r.config.motion);
        d=validRequest();d["step"]="ANIMATIONS";reject(d,"INVALID_COMMAND");
    }
    for(const char* invalid:{"null","true","1","[]","{}","\"BB-000\"","\"BB-005\"","\"BB-01\"","\"BB-001 \"","\"bb-001\"","\"BB-001suffix\""}) {
        auto d=validRequest(),v=value(invalid);d["robot_id"]=v.as<JsonVariant>();reject(d,"INVALID_ROBOT");
    }
    {
        auto d=validRequest();d.remove("robot_id");reject(d,"INVALID_ROBOT");
        d=validRequest();d.remove("robot_mac");reject(d,"DEMO_CALIBRATION_MISMATCH");
    }
    for(const char* invalid:{"null","true","123","[]","{}","\"\"","\"02:ab:cd:00:12\"","\"02-ab-cd-00-12-ef\"","\"02:ab:cd:00:12:eg\"","\"02:ab:cd:00:12:ef \"","\"02:ab:cd:00:12:eff\""}) {
        auto d=validRequest(),v=value(invalid);d["robot_mac"]=v.as<JsonVariant>();reject(d,"DEMO_CALIBRATION_MISMATCH");
    }
    for(const char* invalid:{"null","1","0","[]","{}","\"true\"","\"false\""}) {
        auto d=validRequest(),v=value(invalid);d["motion"]=v.as<JsonVariant>();reject(d,"INVALID_COMMAND");
    }
    for(const char* invalid:{"null","true","1","[]","{}","\"\"","\"reverse\"","\"REVERSE \"","\"COUNTDOWN\"","\"STOP\"","\"ALL\""}) {
        auto d=validRequest(),v=value(invalid);d["step"]=v.as<JsonVariant>();reject(d,"INVALID_COMMAND");
    }
    for(const char* field:{"motion","step"}){auto d=validRequest();d.remove(field);reject(d,"INVALID_COMMAND");}
    for(const char* invalid:{"null","true","123","\"100,200,300,400,500,600\"","{}","[]","[100,200,300,400,500]","[100,200,300,400,500,600,700]"}) {
        auto d=validRequest(),v=value(invalid);d["motion_ms"]=v.as<JsonVariant>();reject(d,"DEMO_CALIBRATION_REQUIRED");
    }
    {
        auto d=validRequest();d.remove("motion_ms");reject(d,"DEMO_CALIBRATION_REQUIRED");
    }
    for(unsigned slot=0;slot<6;++slot)for(const char* invalid:{"null","true","false","-1","0","99","6001","65536","4294967295","18446744073709551615","100.0","100.5","\"100\"","[]","{}"}) {
        auto d=validRequest(),v=value(invalid);d["motion_ms"][slot]=v.as<JsonVariant>();reject(d,"DEMO_CALIBRATION_REQUIRED");
    }
    for(unsigned bound:{100u,6000u}) {
        auto d=validRequest();for(unsigned i=0;i<6;++i)d["motion_ms"][i]=bound;
        DemoTestRequest r;assert(!strcmp(parseDemoTestRequest(d,r),"OK"));
    }
    // Embedded NULs must not smuggle an apparently valid prefix through C strings.
    for(const auto& test: {std::pair<const char*,const char*>{"robot_id","\"BB-001\\u0000suffix\""},
                           {"robot_mac","\"02:ab:cd:00:12:ef\\u0000suffix\""},
                           {"step","\"REVERSE\\u0000suffix\""}}) {
        auto d=validRequest(),v=value(test.second);d[test.first]=v.as<JsonVariant>();
        reject(d,!strcmp(test.first,"robot_id")?"INVALID_ROBOT":!strcmp(test.first,"robot_mac")?"DEMO_CALIBRATION_MISMATCH":"INVALID_COMMAND");
    }
    std::cout<<"Demo test protocol: selected ID/MAC, all steps, strict bool/numeric types, 6-value timing bounds, visual-only animation and atomic rejection passed.\n";
}
