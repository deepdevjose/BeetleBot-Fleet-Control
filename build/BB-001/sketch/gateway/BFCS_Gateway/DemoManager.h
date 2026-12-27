#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/DemoManager.h"
#pragma once
#include "CommandRouter.h"
#include "../../src/fleet/DemoCoordinator.h"
#include "../../src/fleet/DemoTestProtocol.h"
namespace gateway {
inline bool sendDemoCommand(void*,int robot,const bfcs::Command& command,uint32_t now,bool important) {
    return router.command(robot,command,now,important);
}
bfcs::DemoCoordinator demo(state.core,sendDemoCommand);
inline const char* startDemoTest(int session,JsonDocument& document,uint32_t now) {
    if(state.core.sessions[session].user!=0)return "ADMIN_REQUIRED";
    bfcs::DemoTestRequest request;
    const char* parsed=bfcs::parseDemoTestRequest(document,request);
    if(strcmp(parsed,"OK"))return parsed;
    const char* actual=state.core.robots[request.robot].mac;
    if(!actual[0]||strcasecmp(actual,request.mac))return "DEMO_CALIBRATION_MISMATCH";
    return demo.startTest(session,request.config,request.robot,request.step,now);
}
inline const char* startDemo(int session,JsonDocument& document,uint32_t now) {
    if(state.core.sessions[session].user!=0)return "ADMIN_REQUIRED";
    if(!document["motion"].is<bool>())return "INVALID_COMMAND";
    bfcs::DemoConfig config;config.motion=document["motion"];
    if(config.motion) {
        if(!document["motion_ms"].isNull()){
            auto times=document["motion_ms"].as<JsonArrayConst>();
            auto macs=document["robot_macs"].as<JsonArrayConst>();
            if(times.size()!=24||macs.size()!=4)return "DEMO_CALIBRATION_REQUIRED";
            config.measured=true;
            for(int r=0;r<4;++r){
                if(!macs[r].is<const char*>()||!state.core.robots[r].mac[0]||strcasecmp(macs[r].as<const char*>(),state.core.robots[r].mac))return "DEMO_CALIBRATION_MISMATCH";
                for(int n=0;n<6;++n)if(!times[r*6+n].is<unsigned>()||times[r*6+n].as<unsigned>()<100||times[r*6+n].as<unsigned>()>6000)return "DEMO_CALIBRATION_REQUIRED";
                config.leftMs[r]=times[r*6];config.rightMs[r]=times[r*6+1];
                config.left45Ms[r]=times[r*6+2];config.right45Ms[r]=times[r*6+3];
                config.reverseMs[r]=times[r*6+4];config.forwardMs[r]=times[r*6+5];
            }
        }else{
            auto times=document["turn_ms"].as<JsonArrayConst>();
            if(times.size()!=8)return "DEMO_CALIBRATION_REQUIRED";
            for(int r=0;r<4;++r) {
                if(!times[r*2].is<unsigned>()||!times[r*2+1].is<unsigned>()||
                   times[r*2].as<unsigned>()>6000||times[r*2+1].as<unsigned>()>6000)return "DEMO_CALIBRATION_REQUIRED";
                config.leftMs[r]=times[r*2];config.rightMs[r]=times[r*2+1];
            }
        }
    }
    return demo.start(session,config,now);
}
}
