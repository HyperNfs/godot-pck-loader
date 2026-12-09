#pragma once
#include <stdint.h>
#define ORBIS_VIDEO_OUT_FLIP_VSYNC 1
struct OrbisVideoOutBufferAttribute {
    int32_t format, tmode, aspect;
    uint32_t width, height, pixelPitch;
    uint64_t reserved[2];
};
struct OrbisVideoOutFlipStatus {
    uint64_t num, ptime, stime;
    int64_t flipArg;
    uint64_t reserved[2];
    int32_t numGpuFlipPending, numFlipPending, currentBuffer;
    uint32_t reserved1;
};
struct OrbisVideoOutResolutionStatus {
    uint32_t width, height, paneWidth, paneHeight;
    uint64_t refreshRate;
    float screenSize;
    uint16_t flags, reserved0;
    uint32_t reserved1[3];
};
extern "C" {
int32_t sceVideoOutGetResolutionStatus(int32_t, OrbisVideoOutResolutionStatus *);
int32_t sceVideoOutGetFlipStatus(int32_t, OrbisVideoOutFlipStatus *);
int32_t sceVideoOutSubmitFlip(int32_t, int32_t, uint32_t, int64_t);
int32_t sceVideoOutRegisterBuffers(int32_t, int32_t, void *const *, int32_t, const OrbisVideoOutBufferAttribute *);
int32_t sceVideoOutUnregisterBuffers(int32_t, int);
}
