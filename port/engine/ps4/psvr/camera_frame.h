#pragma once

#include <stddef.h>
#include <stdint.h>

// libSceCamera frame descriptor. The layout is the one used by the PS4
// camera library (also documented by shadPS4); the SDK header only exposes
// untyped stubs, so keep every field size/offset checked at compile time.

#define CAMERA_FRAME_DATA_SIZE 0x248

struct CameraFramePosition {
	uint32_t x;
	uint32_t y;
	uint32_t width;
	uint32_t height;
};

struct CameraExposureGain {
	uint32_t exposure_control;
	uint32_t exposure;
	uint32_t gain;
	uint32_t mode;
};

struct CameraWhiteBalance {
	uint32_t white_balance_control;
	uint32_t gain_red;
	uint32_t gain_blue;
	uint32_t gain_green;
};

struct CameraGamma {
	uint32_t gamma_control;
	uint32_t value;
	uint8_t reserved[16];
};

struct CameraMeta {
	uint32_t meta_mode;
	uint32_t format[2][4];
	uint64_t frame[2];
	uint64_t timestamp[2];
	uint32_t device_timestamp[2];
	CameraExposureGain exposure_gain[2];
	CameraWhiteBalance white_balance[2];
	CameraGamma gamma[2];
	uint32_t luminance[2];
	float acceleration_x;
	float acceleration_y;
	float acceleration_z;
	uint64_t vcounter;
	uint32_t reserved[14];
};

struct CameraFrameData {
	uint32_t size;
	uint32_t read_mode;
	CameraFramePosition position[2][4];
	void *plane[2][4];
	uint32_t plane_size[2][4];
	uint32_t status[2];
	CameraMeta meta;
	void *garlic_plane[2][4];
};

static_assert(sizeof(CameraFramePosition) == 0x10, "CameraFramePosition size");
static_assert(sizeof(CameraMeta) == 0x118, "CameraMeta size");
static_assert(sizeof(CameraFrameData) == CAMERA_FRAME_DATA_SIZE, "CameraFrameData size");
static_assert(offsetof(CameraFrameData, position) == 0x08, "CameraFrameData position");
static_assert(offsetof(CameraFrameData, plane) == 0x88, "CameraFrameData plane");
static_assert(offsetof(CameraFrameData, plane_size) == 0xc8, "CameraFrameData plane_size");
static_assert(offsetof(CameraFrameData, status) == 0xe8, "CameraFrameData status");
static_assert(offsetof(CameraFrameData, meta) == 0xf0, "CameraFrameData meta");
static_assert(offsetof(CameraFrameData, garlic_plane) == 0x208, "CameraFrameData garlic_plane");
