#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/FirmwareUpdateManager.h"
#pragma once

#include <esp_ota_ops.h>
// Include after AuthenticationManager.h: the HTTP adapter reuses its session contract.

namespace gateway {
/** Compatibility marker, not a signature. Keep this identifier in future gateway releases. */
inline constexpr char GatewayImageMarker[] = "BFCS_GATEWAY_IMAGE_V1";

/** Return whether the current cookie still identifies an enabled administrator.
 * Caller must hold Guard. Never trust the browser's role or file name.
 */
inline bool firmwareAdministrator(const char* token) {
    const int session = state.core.findToken(token, millis());
    return session >= 0 && state.core.sessions[session].user == 0;
}

/** POST raw application bytes into the inactive OTA slot.
 * HTTPD owns this transaction; the router continues running on its own task.
 * No socket or flash operation occurs under the fleet mutex. A failed transfer
 * leaves the existing boot partition selected. USB remains the recovery path.
 */
inline esp_err_t firmwareUploadHandler(httpd_req_t* request) {
    char token[65], type[48], marker[8];
    if (!cookieToken(request, token)) return response(request,"403 Forbidden","ADMIN_REQUIRED");
    bool admin;
    { Guard guard; admin = firmwareAdministrator(token); }
    if (!admin) return response(request,"403 Forbidden","ADMIN_REQUIRED");
    if (!sameOrigin(request) ||
        httpd_req_get_hdr_value_str(request,"X-BFCS",marker,sizeof(marker)) != ESP_OK || !same(marker,"1") ||
        httpd_req_get_hdr_value_str(request,"Content-Type",type,sizeof(type)) != ESP_OK || !same(type,"application/octet-stream"))
        return response(request,"403 Forbidden","INVALID_UPLOAD_HEADERS");

    const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
    if (!partition || partition == esp_ota_get_running_partition())
        return response(request,"409 Conflict","OTA_PARTITION_REQUIRED");
    if (request->content_len < 256 || request->content_len > partition->size)
        return response(request,"413 Payload Too Large","INVALID_FIRMWARE_SIZE");

    // Maintenance starts atomically with the fleet check. Power off all robots:
    // HTTP uploads occupy HTTPD and flash writes can delay normal scheduling.
    const char* blocked = nullptr;
    {
        Guard guard;
        if (!firmwareAdministrator(token)) blocked="ADMIN_REQUIRED";
        else if (!state.ready || state.fault || state.updating) blocked="UPDATE_UNAVAILABLE";
        else if (state.core.demoActive) blocked="DEMO_ACTIVE";
        else {
            for (int r=0;r<bfcs::RobotCount;++r)
                if (state.core.healthy(r,millis()) || state.core.robots[r].owner>=0) blocked="DISCONNECT_ROBOTS";
        }
        if (!blocked) state.updating=true;
    }
    if (blocked) return response(request,"409 Conflict",blocked);

    esp_ota_handle_t handle=0;
    bool opened=false, compatible=false;
    size_t received=0, matched=0;
    const uint32_t started=millis();
    const char* failure=nullptr;
    if (esp_ota_begin(partition, OTA_WITH_SEQUENTIAL_WRITES, &handle)!=ESP_OK) failure="OTA_BEGIN_FAILED";
    else opened=true;
    uint8_t buffer[2048];
    while (!failure && received < request->content_len) {
        if (uint32_t(millis()-started)>120000) { failure="UPLOAD_TIMEOUT"; break; }
        { Guard guard; admin=firmwareAdministrator(token); }
        if (!admin) { failure="SESSION_EXPIRED"; break; }
        size_t remaining=request->content_len-received;
        const int n=httpd_req_recv(request,reinterpret_cast<char*>(buffer),remaining<sizeof(buffer)?remaining:sizeof(buffer));
        if (n<=0) { failure="UPLOAD_INTERRUPTED"; break; }
        if (!received && buffer[0]!=0xe9) { failure="INVALID_APPLICATION_IMAGE"; break; }
        // Match across chunk boundaries, including the terminating NUL.
        for (int i=0;i<n && !compatible;++i) {
            if (buffer[i]==uint8_t(GatewayImageMarker[matched])) ++matched;
            else matched=buffer[i]==uint8_t(GatewayImageMarker[0])?1:0;
            if (matched==sizeof(GatewayImageMarker)) compatible=true;
        }
        if (esp_ota_write(handle,buffer,n)!=ESP_OK) { failure="OTA_WRITE_FAILED"; break; }
        received+=n;
    }
    if (!failure && !compatible) failure="WRONG_FIRMWARE_TARGET";
    if (!failure) {
        const esp_err_t result=esp_ota_end(handle);
        opened=false; // esp_ota_end releases its handle even when validation fails.
        if (result!=ESP_OK) failure="INVALID_APPLICATION_IMAGE";
    }
    if (opened) esp_ota_abort(handle);
    if (!failure) {
        { Guard guard; admin=firmwareAdministrator(token); }
        if (!admin) failure="SESSION_EXPIRED";
        else if (esp_ota_set_boot_partition(partition)!=ESP_OK) failure="OTA_ACTIVATION_FAILED";
    }
    if (failure) {
        state.updating=false;
        httpd_resp_set_hdr(request,"Connection","close");
        response(request,"400 Bad Request",failure);
        return ESP_FAIL; // Close the connection: unread upload bytes must not become a request.
    }
    state.rebootAt=millis()+2000;
    return response(request,"200 OK","UPDATE_ACCEPTED_REBOOTING");
}
} // namespace gateway
