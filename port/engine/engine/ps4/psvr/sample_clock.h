// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

// SDK sample times need not share the application's clock epoch.
struct PsvrSampleClock {
    uint64_t sample = 0;
    uint64_t arrival = 0;

    bool fresh(uint64_t next, uint64_t now)
    {
        if (!next) {
            sample = arrival = 0;
            return false;
        }
        if (next != sample) {
            arrival = sample && next > sample ? now : 0;
            sample = next;
        }
        return arrival && now >= arrival && now - arrival <= 250000;
    }
};
