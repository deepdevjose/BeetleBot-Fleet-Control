// Exercise the production HTTP transaction using deterministic flash/session substitutes.
#include <cassert>
#include <iostream>
#include "../gateway/BFCS_Gateway/FirmwareUpdateManager.h"

httpd_req_t request() {
    began=activated=aborted=false;validImage=enabled=true;now=0;
    gateway::state.core={};gateway::state.updating=false;gateway::state.rebootAt=0;
    httpd_req_t r;r.bytes.resize(4096);r.bytes[0]=0xe9;
    // Deliberately cross the 2 KiB receive boundary.
    memcpy(r.bytes.data()+2040,gateway::GatewayImageMarker,sizeof(gateway::GatewayImageMarker));
    r.content_len=r.bytes.size();r.headers={{"X-BFCS","1"},{"Content-Type","application/octet-stream"}};
    return r;
}
int main(){
    auto r=request();r.cookie=false;gateway::firmwareUploadHandler(&r);assert(!began&&r.result=="ADMIN_REQUIRED");
    r=request();gateway::state.core.sessions[0].user=1;gateway::firmwareUploadHandler(&r);assert(!began&&r.result=="ADMIN_REQUIRED");
    r=request();r.origin=false;gateway::firmwareUploadHandler(&r);assert(!began);
    r=request();r.headers.erase("X-BFCS");gateway::firmwareUploadHandler(&r);assert(!began);
    r=request();gateway::state.core.online=true;gateway::firmwareUploadHandler(&r);assert(!began&&r.result=="DISCONNECT_ROBOTS");
    r=request();gateway::state.core.demoActive=true;gateway::firmwareUploadHandler(&r);assert(!began);
    r=request();gateway::state.core.robots[0].owner=0;gateway::firmwareUploadHandler(&r);assert(!began);
    r=request();r.content_len=destination.size+1;gateway::firmwareUploadHandler(&r);assert(!began);
    r=request();r.interrupt=true;gateway::firmwareUploadHandler(&r);assert(aborted&&!activated&&!gateway::state.updating);
    r=request();r.expire=true;gateway::firmwareUploadHandler(&r);assert(aborted&&!activated);
    r=request();r.bytes.resize(3000);gateway::firmwareUploadHandler(&r);assert(aborted&&!activated);
    r=request();r.bytes[2040]=0;gateway::firmwareUploadHandler(&r);assert(aborted&&!activated&&r.result=="WRONG_FIRMWARE_TARGET");
    r=request();validImage=false;gateway::firmwareUploadHandler(&r);assert(!activated&&r.result=="INVALID_APPLICATION_IMAGE");
    r=request();gateway::firmwareUploadHandler(&r);assert(activated&&gateway::state.updating&&gateway::state.rebootAt==2000&&r.result=="UPDATE_ACCEPTED_REBOOTING");
    std::cout<<"OTA authorization, maintenance, interruption, target validation and activation passed\n";
}
