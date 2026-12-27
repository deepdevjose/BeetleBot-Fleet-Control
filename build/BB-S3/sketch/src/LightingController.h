#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/LightingController.h"
#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "../RobotConfig.h"

class LightingController {
public:
    LightingController()
        : strip_(RobotPins::RGB_COUNT,
                 RobotPins::RGB_DATA,
                 NEO_GRB + NEO_KHZ800) {}

    void begin() {
        strip_.begin();
        strip_.setBrightness(28);
        strip_.clear();
        strip_.show();

        buzzerReady_ = ledcAttach(
            RobotPins::BUZZER,
            2000,
            8
        );

        if (!buzzerReady_) {
            Serial.println("[LIGHT] Buzzer PWM unavailable; RGB remains active.");
        } else {
            ledcWriteTone(RobotPins::BUZZER, 0);
        }
    }

    void setColor(uint8_t red, uint8_t green, uint8_t blue) {
        const uint32_t color = strip_.Color(red, green, blue);
        for (uint8_t i = 0; i < RobotPins::RGB_COUNT; ++i) {
            pixel(i, color);
        }
        flush();
    }

    void showStatus(bool selected, bool broadcast) {
        if (broadcast) {
            setColor(90, 0, 150);       // purple: all robots active
        } else if (selected) {
            setColor(0, 110, 180);      // cyan-blue: this robot selected
        } else {
            setColor(0, 12, 28);        // dim blue: standby
        }
    }

    void silence() {
        if (buzzerReady_) ledcWriteTone(RobotPins::BUZZER, 0);
        toneActive_ = false;
    }

    void showChase(uint8_t phase, uint8_t red, uint8_t green, uint8_t blue) {
        for (uint8_t i = 0; i < RobotPins::RGB_COUNT; ++i) {
            const bool bright = i == (phase % RobotPins::RGB_COUNT);
            pixel(i, strip_.Color(
                bright ? red : red / 8,
                bright ? green : green / 8,
                bright ? blue : blue / 8));
        }
        flush();
    }

    bool buzzerReady()const{return buzzerReady_;}
    void animate(uint8_t program,uint8_t phase,uint32_t color){
        const uint8_t r=color>>16,g=color>>8,b=color;
        for(uint8_t i=0;i<RobotPins::RGB_COUNT;++i){
            uint32_t value=color;
            const uint8_t p=uint8_t(phase*5);
            const uint8_t pulse=p<128?p*2:(255-p)*2;
            const uint32_t hash=(uint32_t(phase)+1)*1103515245u+uint32_t(i+1)*12345u;
            switch(program){
                case 1:{const uint32_t ease=uint32_t(pulse)*pulse*(765-2*pulse);value=scaled(r,g,b,8+ease*247/16581375u);break;}
                case 2:{const uint8_t tail=(phase-i+RobotPins::RGB_COUNT)%RobotPins::RGB_COUNT;value=scaled(r,g,b,255/(1+tail*4));break;}
                case 3:value=((phase/3+i)%2)?0xff1400:0x004cff;break;
                case 4:value=strip_.Color(140+(hash>>24)%116,12+(hash>>16)%70,0);break;
                case 5:value=scaled(r,g,b,i==(hash>>24)%RobotPins::RGB_COUNT?255:12);break;
                case 6:{const uint8_t hue=phase*3+i*64;if(hue<85)value=strip_.Color(hue*3,255-hue*3,0);else if(hue<170)value=strip_.Color(255-(hue-85)*3,0,(hue-85)*3);else value=strip_.Color(0,(hue-170)*3,255-(hue-170)*3);break;}
            }
            pixel(i,value);
        }
        flush();
    }

    void beep(uint16_t frequencyHz,
              uint16_t durationMs,
              uint32_t now) {
        if (!buzzerReady_ || frequencyHz == 0 || durationMs == 0) {
            return;
        }

        ledcWriteTone(RobotPins::BUZZER, frequencyHz);
        toneActive_ = true;
        toneDeadlineMs_ = now + durationMs;
    }

    void update(uint32_t now) {
        if (toneActive_ &&
            static_cast<int32_t>(now - toneDeadlineMs_) >= 0) {
            ledcWriteTone(RobotPins::BUZZER, 0);
            toneActive_ = false;
        }
    }

private:
    Adafruit_NeoPixel strip_;
    bool buzzerReady_ = false;
    bool toneActive_ = false;
    uint32_t toneDeadlineMs_ = 0;
    uint32_t colors_[RobotPins::RGB_COUNT]={};
    bool dirty_=false;
    void pixel(uint8_t i,uint32_t color){if(colors_[i]!=color){colors_[i]=color;strip_.setPixelColor(i,color);dirty_=true;}}
    void flush(){if(dirty_){strip_.show();dirty_=false;}}
    uint32_t scaled(uint8_t r,uint8_t g,uint8_t b,uint8_t scale){return strip_.Color(uint16_t(r)*scale/255,uint16_t(g)*scale/255,uint16_t(b)*scale/255);}
};
