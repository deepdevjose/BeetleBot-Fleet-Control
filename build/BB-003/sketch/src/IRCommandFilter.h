#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/IRCommandFilter.h"
#pragma once

#include <stdint.h>

// Independent of IRremote so noisy-input and millis rollover can be tested
// without hardware. The caller checks the protocol/error flags and key map.
class IRCommandFilter {
public:
    enum class Result : uint8_t { REJECT, COMMAND, HELD_FRAME };

    Result accept(bool validProtocol, bool hasError, bool shortRepeat,
                  bool repeatFlag, bool knownCode, uint32_t raw,
                  uint16_t address, uint16_t command, uint32_t now) {
        if (!validProtocol || hasError || (!shortRepeat && !knownCode)) {
            reset();
            return Result::REJECT;
        }

        if (shortRepeat || (repeatFlag && armed_ && raw == lastRaw_)) {
            if (!armed_ || address != address_ || command != command_ ||
                static_cast<uint32_t>(now - lastSignalMs_) > MAX_REPEAT_GAP_MS) {
                reset();
                return Result::REJECT;
            }
            lastSignalMs_ = now;
            return Result::HELD_FRAME;
        }

        // A full, different key can be flagged as NEC2 repeat merely because
        // it arrived quickly. Keep OK and rapid symbol changes responsive.
        armed_ = true;
        lastRaw_ = raw;
        address_ = address;
        command_ = command;
        lastSignalMs_ = now;
        return Result::COMMAND;
    }

    void reset() { armed_ = false; }

    uint32_t lastCode() const { return lastRaw_; }

private:
    static constexpr uint32_t MAX_REPEAT_GAP_MS = 220;
    bool armed_ = false;
    uint32_t lastRaw_ = 0;
    uint16_t address_ = 0;
    uint16_t command_ = 0;
    uint32_t lastSignalMs_ = 0;
};
