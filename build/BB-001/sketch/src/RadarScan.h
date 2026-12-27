#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/RadarScan.h"
#pragma once

#include <stdint.h>

namespace RadarScan {
    constexpr uint16_t FRAME_MS = 80;
    constexpr uint32_t LEG_MS = 2000;
    constexpr uint32_t SWEEP_MS = 4 * LEG_MS;

    // One sweep: center, left, center, right, center. Ease to rest at each stop.
    inline int relativeDegrees(uint32_t elapsedMs, int limitDegrees = 30) {
        if (elapsedMs >= SWEEP_MS) return 0;
        const int positions[] = {0, -limitDegrees, 0, limitDegrees, 0};
        const unsigned leg = elapsedMs / LEG_MS;
        const int64_t progress = elapsedMs % LEG_MS;
        const int64_t eased = progress * progress * (3 * LEG_MS - 2 * progress);
        constexpr int64_t denominator = int64_t(LEG_MS) * LEG_MS * LEG_MS;
        return positions[leg] + int((positions[leg + 1] - positions[leg]) * eased / denominator);
    }
}
