#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/IRremote.hpp"
#pragma once
#include <cstdint>
// Include the real library's legacy macro to catch accidental name clashes.
#define REPEAT 0xFFFFFFFF
constexpr uint8_t IRDATA_FLAGS_IS_REPEAT = 1;
constexpr uint8_t IRDATA_FLAGS_PARITY_FAILED = 4;
constexpr uint8_t IRDATA_FLAGS_WAS_OVERFLOW = 64;
constexpr bool DISABLE_LED_FEEDBACK = false;
enum decode_type_t { UNKNOWN, NEC, NEC2, SONY };
struct FakeIRData {
    uint32_t decodedRawData = 0;
    uint16_t address = 0, command = 0;
    uint16_t rawlen = 68;
    uint8_t numberOfBits = 32, flags = 0;
    decode_type_t protocol = NEC;
};
struct FakeReceiver {
    FakeIRData decodedIRData;
    bool available = false;
    void begin(int, bool) {}
    bool decode() { return available; }
    void resume() { available = false; }
};
inline FakeReceiver IrReceiver;
