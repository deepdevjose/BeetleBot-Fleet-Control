#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/Arduino.h"
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
using byte = uint8_t;
constexpr int OUTPUT = 1, INPUT=0, CHANGE=3, LOW = 0, HIGH = 1;
#define ARDUINO_ISR_ATTR
inline int fakeInput[40]={},fakeAnalog[40]={};
inline uint32_t fakeMicroExtra=0;
inline void (*fakeIsr[40])(void*)={};inline void* fakeIsrContext[40]={};
inline int digitalRead(int pin){return fakeInput[pin];}
inline int analogRead(int pin){return fakeAnalog[pin];}
inline void analogReadResolution(int){}
inline int digitalPinToInterrupt(int pin){return pin;}
inline void attachInterruptArg(int pin,void(*fn)(void*),void* ctx,int){fakeIsr[pin]=fn;fakeIsrContext[pin]=ctx;}
inline void noInterrupts(){} inline void interrupts(){}
inline void delayMicroseconds(uint32_t us){fakeMicroExtra+=us;}

inline uint32_t fakeNow = 0;
inline uint32_t fakeDuty[40] = {};
inline uint32_t fakePwmAttachCount[40] = {}, fakePwmWriteCount[40] = {};
inline int fakePinMode[40] = {};
inline uint32_t fakeTone = 0;
inline int fakeDirection[40] = {};
inline uint32_t millis() { return fakeNow; }
inline uint32_t micros(){return fakeNow*1000+fakeMicroExtra;}
inline void delay(uint32_t ms) { fakeNow += ms; }
inline void pinMode(int pin, int mode) { fakePinMode[pin] = mode; }
inline void digitalWrite(int pin, int value) { fakeDirection[pin] = value; }
inline bool ledcAttach(int, uint32_t, int) { return true; }
inline bool fakeServoAttachReady = true;
inline bool ledcAttachChannel(int pin, uint32_t, int, int) { ++fakePwmAttachCount[pin]; return fakeServoAttachReady; }
inline bool ledcDetach(int pin) { fakeDuty[pin] = 0; return true; }
inline bool fakeNextPwmWriteFails = false;
inline uint32_t ledcRead(int pin){return fakeDuty[pin];}
inline bool ledcWrite(int pin, uint32_t value) {
    ++fakePwmWriteCount[pin];
    if (fakeNextPwmWriteFails) { fakeNextPwmWriteFails = false; return false; }
    fakeDuty[pin] = value;
    return true;
}
inline uint32_t ledcWriteTone(int, uint32_t hz) { fakeTone = hz; return hz; }
inline std::string fakeSerialInput;
struct FakeSerial {
    void begin(int) {}
    int available() { return static_cast<int>(fakeSerialInput.size()); }
    int read() {
        if (fakeSerialInput.empty()) return -1;
        const unsigned char value = fakeSerialInput.front();
        fakeSerialInput.erase(0, 1);
        return value;
    }
    void println(const char * = "") {}
    template<typename... Args> void printf(const char *, Args...) {}
};
inline FakeSerial Serial;
