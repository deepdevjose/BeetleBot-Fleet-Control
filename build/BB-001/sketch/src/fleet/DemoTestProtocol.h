#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/DemoTestProtocol.h"
#pragma once
#include <ArduinoJson.h>
#include "DemoTestPlan.h"

namespace bfcs {
struct DemoTestRequest {
    int robot=-1;
    char mac[18]={};
    DemoTestStep step{};
    DemoConfig config;
};
inline bool demoTestMac(const char* mac) {
    if(!mac||strlen(mac)!=17)return false;
    for(unsigned i=0;i<17;++i) {
        const char c=mac[i];
        if(i%3==2){if(c!=':')return false;}
        else if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
    }
    return true;
}
// Authentication, request age and sequence are checked by the shared WebSocket
// router. Parse into a temporary object so an invalid request changes no state.
inline const char* parseDemoTestRequest(JsonDocument& document,DemoTestRequest& output) {
    DemoTestRequest request;
    if(!document["robot_id"].is<const char*>()||document["robot_id"].as<JsonString>().size()!=6||
       (request.robot=robotIndex(document["robot_id"]))<0)return "INVALID_ROBOT";
    if(!document["robot_mac"].is<const char*>()||document["robot_mac"].as<JsonString>().size()!=17||!demoTestMac(document["robot_mac"]))return "DEMO_CALIBRATION_MISMATCH";
    if(!document["step"].is<const char*>()||document["step"].as<JsonString>().size()!=strlen(document["step"].as<const char*>())||!demoTestStepFrom(document["step"],request.step)||
       !document["motion"].is<bool>())return "INVALID_COMMAND";
    request.config.motion=document["motion"];
    if(request.step==DemoTestStep::Animations&&request.config.motion)return "INVALID_COMMAND";
    memcpy(request.mac,document["robot_mac"].as<const char*>(),18);
    if(request.config.motion) {
        const auto times=document["motion_ms"].as<JsonArrayConst>();
        if(times.size()!=6)return "DEMO_CALIBRATION_REQUIRED";
        for(unsigned n=0;n<6;++n)
            if(!times[n].is<unsigned>()||times[n].as<unsigned>()<100||times[n].as<unsigned>()>6000)return "DEMO_CALIBRATION_REQUIRED";
        const unsigned r=request.robot;
        request.config.measured=true;
        request.config.leftMs[r]=times[0];request.config.rightMs[r]=times[1];
        request.config.left45Ms[r]=times[2];request.config.right45Ms[r]=times[3];
        request.config.reverseMs[r]=times[4];request.config.forwardMs[r]=times[5];
    }
    output=request;
    return "OK";
}
}
