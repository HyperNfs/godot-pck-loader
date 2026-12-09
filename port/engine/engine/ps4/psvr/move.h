// SPDX-License-Identifier: MIT
#pragma once
#include "tracker.h"
#include "sample_clock.h"

#define MOVE_MAX 2

// ALVR-PS4 hardware mapping. Select/screenshots and PS remain system-owned.
enum MoveButton : uint16_t {
    MOVE_BUTTON_MOVE = 0x0004,
    MOVE_BUTTON_START = 0x0008,
    MOVE_BUTTON_TRIANGLE = 0x0010,
    MOVE_BUTTON_CIRCLE = 0x0020,
    MOVE_BUTTON_CROSS = 0x0040,
    MOVE_BUTTON_SQUARE = 0x0080,
};

// Tracking and button bits adapted from ALVR-PS4's MIT-licensed client/src/move.cpp.
// libSceVrTracker owns the sphere LEDs; never fight it with manual colours.
struct MoveController {
    int handle = -1;
    int owner = -1;
    bool connected = false;
    bool tracked = false;
    uint16_t buttons = 0;
    uint16_t trigger = 0; // 0..255; reset on read failure, disconnect or stale input.
    uint64_t next_retry_us = 0;
    PsvrSampleClock clock, input_clock;
    TrackedDevice track{};
};

// One playing user's two SDK slots; absent/asleep controllers may connect later.
// Call after tracker_start. Arrays/modules must survive until stop succeeds.
bool move_start(int move_module, int user_id, MoveController controllers[MOVE_MAX]);
void move_update(MoveController controllers[MOVE_MAX]);
// Unregister before closing handles; a failed stop retains ownership for retry.
bool move_stop(MoveController controllers[MOVE_MAX]);
