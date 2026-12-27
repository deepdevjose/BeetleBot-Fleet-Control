#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/StatusLEDController.h"
#pragma once
#include <Arduino.h>
#include "GatewayState.h"
namespace gateway {
class StatusLEDController {
public:
    void begin() {pinMode(4,OUTPUT);pinMode(5,OUTPUT);digitalWrite(4,LOW);digitalWrite(5,LOW);}
    void update(uint32_t now,bool ready,bool fault,bool degraded) {
        digitalWrite(4,fault?LOW:ready?HIGH:((now/250)%2?HIGH:LOW));
        digitalWrite(5,fault?HIGH:degraded&&((now/500)%2)?HIGH:LOW);
    }
} leds;
inline void ledWorker(void*) {
    for(;;) {
        bool degraded=false;
        if(state.ready.load() && xSemaphoreTake(state.mutex,0)==pdTRUE) {
            for(int i=0;i<4;++i)if(!state.core.healthy(i,millis())||state.core.robots[i].stopPending)degraded=true;
            xSemaphoreGive(state.mutex);
        }
        leds.update(millis(),state.ready.load(),state.fault.load(),degraded);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}
