#pragma once

#include <stdint.h>

#include "camera_frame.h"

// PlayStation Camera, configured the way PSVR games do it for libSceVrTracker
// (sequence and values taken from Beat Saber's PSVR subsystem, see
// reference/decomp/beatsaber_psvr.c).

struct CameraState {
    int handle = -1; // >= 0 while owned, including partial startup
    uint32_t config_type = 0; // 5 (tracker profile 100) or 4 (profile 0)
    bool started = false;
};

// Call stop even after a failed start; configuration failure can leave an open handle.
bool camera_start(int camera_module, CameraState *st);
// Fills a CAMERA_FRAME_DATA_SIZE-byte frame descriptor. Returns the SDK error code.
int camera_get_frame(CameraState *st, CameraFrameData *frame_data);
// False retains pending ownership for retry; keep the module loaded.
bool camera_stop(int camera_module, CameraState *st);
