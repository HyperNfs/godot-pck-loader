#pragma once
#include <stdint.h>
#define ORBIS_VIDEO_USER_MAIN 0xff
#define ORBIS_VIDEO_OUT_BUS_MAIN 0
#define ORBIS_VIDEO_OUT_FLIP_VSYNC 1
#define ORBIS_VIDEO_OUT_FLIP_60HZ 0
#define ORBIS_VIDEO_OUT_TILING_MODE_LINEAR 1
#define ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9 0
#define ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB 0x80002200
struct OrbisVideoOutBufferAttribute { uint32_t width, height; };
typedef struct OrbisVideoOutBufferAttribute OrbisVideoOutBufferAttribute;
typedef struct { int32_t numFlipPending; } OrbisVideoOutFlipStatus;
int32_t sceVideoOutOpen(int32_t, int32_t, int32_t, const void *);
int32_t sceVideoOutClose(int32_t);
void sceVideoOutSetBufferAttribute(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
int32_t sceVideoOutRegisterBuffers(int32_t, int32_t, void *const *, int32_t, const OrbisVideoOutBufferAttribute *);
int32_t sceVideoOutSetFlipRate(int32_t, int32_t);
int32_t sceVideoOutGetFlipStatus(int32_t, OrbisVideoOutFlipStatus *);
int32_t sceVideoOutSubmitFlip(int32_t, int32_t, uint32_t, int64_t);
