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
        set(0,0,0);
    }
    void update(uint32_t now,bool ready,bool fault,unsigned online) {
        if (fault) { set(255,0,0); return; }
        if (!ready) { set(255,0,0); return; }
        if (online == 0) {
            const uint8_t level = (now / 350) % 2 ? 255 : 35;
            set(level,0,0);
            return;
        }
        const uint8_t progress = online >= 4 ? 255 : uint8_t(online * 255 / 4);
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
        unsigned online=0;
        if(state.ready.load() && xSemaphoreTake(state.mutex,0)==pdTRUE) {
            for(int i=0;i<bfcs::RobotCount;++i)
                if(state.core.healthy(i,millis())) ++online;
            xSemaphoreGive(state.mutex);
        }
        leds.update(millis(),state.ready.load(),state.fault.load(),online);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
}
