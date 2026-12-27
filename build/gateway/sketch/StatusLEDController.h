#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/StatusLEDController.h"
#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "GatewayState.h"
namespace gateway {
class StatusLEDController {
public:
    void begin() {
        led_.begin();
        led_.setBrightness(80);
        set(255,0,0);
    }
    void update(uint32_t now,bool ready,bool fault,unsigned online) {
        if (fault) { set(255,0,0); return; }
        if (!ready) { set(255,0,0); return; }
        if (online == 0) {
            const unsigned phase=now%1600;
            const uint8_t level=35+220*(phase<800?phase:1600-phase)/800;
            set(level,0,0);
            return;
        }
        const uint8_t progress = online >= bfcs::RobotCount ? 255 : uint8_t((online-1)*255/(bfcs::RobotCount-1));
        set(progress,progress,255);
    }
private:
    Adafruit_NeoPixel led_{1,48,NEO_GRB + NEO_KHZ800};
    void set(uint8_t r,uint8_t g,uint8_t b) {
        led_.setPixelColor(0,led_.Color(r,g,b));
        led_.show();
    }
} leds;
inline void ledWorker(void*) {
    for(;;) {
        static unsigned online=0; // Preserve the last snapshot while the router holds its lock.
        if(state.ready.load() && xSemaphoreTake(state.mutex,0)==pdTRUE) {
            online=0;
            for(int i=0;i<bfcs::RobotCount;++i)
                if(state.core.healthy(i,millis())) ++online;
            xSemaphoreGive(state.mutex);
        }
        leds.update(millis(),state.ready.load(),state.fault.load(),online);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}
