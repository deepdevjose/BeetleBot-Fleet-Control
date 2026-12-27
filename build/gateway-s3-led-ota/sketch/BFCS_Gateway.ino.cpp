#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/BFCS_Gateway.ino"
/* BFCS gateway: dedicated ESP32-S3-WROOM-1. */
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <esp_netif.h>
#include <dhcpserver/dhcpserver.h>
#include <ArduinoOTA.h>
#include "GatewayState.h"
#include "StatusLEDController.h"
#include "CommandRouter.h"
#include "WebServerManager.h"
#include "FleetTelemetry.h"

static_assert(CONFIG_LWIP_MAX_SOCKETS>=16,"BFCS requires at least 16 SDK sockets");
static_assert(CONFIG_ESP_WIFI_ESPNOW_MAX_ENCRYPT_NUM<=7,"SDK encryption key allocation cannot serve 10 AP clients");
static_assert(CONFIG_IDF_TARGET_ESP32S3,"Build the gateway for ESP32-S3-WROOM-1");

static_assert(CONFIG_LWIP_DHCPS_MAX_STATION_NUM>=5,"Five browser stations need DHCP leases");

#line 21 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/BFCS_Gateway.ino"
static bool startAccessPoint();
#line 46 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/BFCS_Gateway.ino"
void setup();
#line 76 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/BFCS_Gateway.ino"
void loop();
#line 21 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/BFCS_Gateway.ino"
static bool startAccessPoint() {
    WiFi.persistent(false);WiFi.mode(WIFI_AP);WiFi.setSleep(false);
    const auto auth=provision::OpenAccessPoint?WIFI_AUTH_OPEN:WIFI_AUTH_WPA2_PSK;
    if(!WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0),IPAddress(192,168,4,100))||
       !WiFi.softAP(provision::SSID,provision::OpenAccessPoint?nullptr:provision::WifiPassword,provision::Channel,false,10))return false;
    dhcps_lease_t lease{};
    if(esp_netif_dhcps_option(WiFi.AP.netif(),ESP_NETIF_OP_GET,ESP_NETIF_REQUESTED_IP_ADDRESS,&lease,sizeof(lease))!=ESP_OK ||
       lease.start_ip.addr!=uint32_t(IPAddress(192,168,4,100)))return false;
    Serial.printf("[BFCS] DHCP pool readback: %s..%s (SDK lease slots=%u); robots static .11..14\n",
        IPAddress(lease.start_ip.addr).toString().c_str(),IPAddress(lease.end_ip.addr).toString().c_str(),CONFIG_LWIP_DHCPS_MAX_STATION_NUM);
    wifi_config_t config{};
    if(esp_wifi_get_config(WIFI_IF_AP,&config)!=ESP_OK)return false;
    // Read back the requested mode; do not inherit a previously stored AP password.
    config.ap.authmode=auth;
    if(!provision::OpenAccessPoint)config.ap.pairwise_cipher=WIFI_CIPHER_TYPE_CCMP;
    if(provision::OpenAccessPoint)memset(config.ap.password,0,sizeof(config.ap.password));
    if(esp_wifi_set_config(WIFI_IF_AP,&config)!=ESP_OK||esp_wifi_get_config(WIFI_IF_AP,&config)!=ESP_OK)return false;
    // Cipher is irrelevant for OPEN and the SDK may normalize that field.
    if(config.ap.max_connection!=10||config.ap.authmode!=auth||
       (provision::OpenAccessPoint?config.ap.password[0]!=0:config.ap.pairwise_cipher!=WIFI_CIPHER_TYPE_CCMP)||
       WiFi.softAPIP()!=IPAddress(192,168,4,1))return false;
    Serial.printf("[BFCS] AP config readback: max_connection=%u channel=%u auth=%s sdk=%s; physical station capacity UNTESTED\n",
        config.ap.max_connection,config.ap.channel,provision::OpenAccessPoint?"OPEN":"WPA2",esp_get_idf_version());
    return true;
}
void setup() {
    Serial.begin(115200);gateway::leds.begin();gateway::leds.update(millis(),false,false,false);
    auto& state=gateway::state;
    state.resetReason=esp_reset_reason();
    Serial.printf("[BFCS] Reset reason=%lu\n",static_cast<unsigned long>(state.resetReason));
    state.mutex=xSemaphoreCreateMutex();
    state.inbound=xQueueCreate(32,sizeof(gateway::Inbound));state.urgent=xQueueCreate(16,sizeof(gateway::Inbound));
    state.outbound=xQueueCreate(16,sizeof(gateway::Outbound));
    // Keep large dashboard payloads in PSRAM, leaving internal RAM for Wi-Fi
    // and the small control/safety queues.
    static StaticQueue_t telemetryControl;
    auto* telemetryStorage=static_cast<uint8_t*>(ps_malloc(6*sizeof(gateway::TelemetryOutbound)));
    state.telemetry=telemetryStorage?
        xQueueCreateStatic(6,sizeof(gateway::TelemetryOutbound),telemetryStorage,&telemetryControl):
        xQueueCreate(6,sizeof(gateway::TelemetryOutbound));
    if(!state.mutex||!state.inbound||!state.urgent||!state.outbound||!state.telemetry) {state.fault=true;return;}
    if(xTaskCreatePinnedToCore(gateway::ledWorker,"bfcs-leds",2048,nullptr,1,nullptr,0)!=pdPASS) {state.fault=true;return;}
    if(!gateway::initAccounts()||!startAccessPoint()||!gateway::router.begin()||!gateway::startWeb()) {state.fault=true;Serial.println("[BFCS] Initialization fault; inspect NVS/AP/socket/task setup.");return;}
    ArduinoOTA.setHostname("beetlebot-gateway");
    ArduinoOTA.onStart([](){ Serial.println("[OTA] Update started"); });
    ArduinoOTA.onEnd([](){ Serial.println("[OTA] Update finished"); });
    ArduinoOTA.onError([](ota_error_t error){ Serial.printf("[OTA] Error=%u\n", static_cast<unsigned>(error)); });
    ArduinoOTA.begin();
    state.ready=true;state.core.log(millis(),"Gateway ready; AP limit read back as 10 (not load tested)");
    Serial.println("[BFCS] gateway-1.8.0-demo-test ready: http://192.168.4.1/ UDP4210 WS /ws. LEDs GPIO4/5.");
    Serial.printf("[BFCS] ESP32-S3 flash=%lu PSRAM=%lu bytes\n", static_cast<unsigned long>(ESP.getFlashChipSize()),static_cast<unsigned long>(ESP.getPsramSize()));
    Serial.printf("[BFCS] Boot resources: heap=%lu min_heap=%lu router_stack_bytes=%lu stations=%u\n",
        static_cast<unsigned long>(ESP.getFreeHeap()),static_cast<unsigned long>(ESP.getMinFreeHeap()),
        static_cast<unsigned long>(uxTaskGetStackHighWaterMark(nullptr)),WiFi.softAPgetStationNum());
}
void loop() {
    uint32_t started=micros(),now=millis();auto& state=gateway::state;
    ArduinoOTA.handle();
    if(state.ready&&!state.fault) {
        gateway::Guard g;
        gateway::router.receive(now);
        state.core.tick(millis());
        // Safety commands bypass normal movement backlog.
        gateway::Inbound message;
        for(int n=0;n<8&&xQueueReceive(state.urgent,&message,0)==pdTRUE;++n)gateway::processMessage(message,millis());
        gateway::router.safety(millis());
        for(int n=0;n<8&&xQueueReceive(state.inbound,&message,0)==pdTRUE;++n)gateway::processMessage(message,millis());
        state.core.tick(millis());gateway::router.safety(millis());
        gateway::demo.tick(millis());
        static uint32_t lastTelemetry=0,lastOwnershipRevision=0;
        if(bfcs::elapsed(now,lastTelemetry,500)||lastOwnershipRevision!=state.core.ownershipRevision) {
            lastTelemetry=now;lastOwnershipRevision=state.core.ownershipRevision;
            gateway::fleetTelemetry(millis());
        }
        state.routerStack=uxTaskGetStackHighWaterMark(nullptr);
    }
    if(!state.ready && state.fault) gateway::leds.update(millis(),false,true,false);
    uint32_t duration=micros()-started;if(duration>state.maxLoopUs)state.maxLoopUs=duration;
    delay(1); // Yield only; no socket waits or password hashing in this task.
}

