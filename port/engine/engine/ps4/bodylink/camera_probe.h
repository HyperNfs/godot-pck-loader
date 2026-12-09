#pragma once

#include <stdint.h>

struct CameraFrameData;

namespace bodylink {

struct CameraProbeStats {
	uint64_t frames_seen;
	uint64_t samples;
	uint64_t valid_samples;
	uint64_t pixel_samples;
	uint64_t dropped;
	uint64_t invalid;
	uint64_t overruns;
	uint64_t truncated;
	uint64_t bytes_copied;
	uint64_t copy_us_total;
	uint64_t copy_us_max;
	uint64_t worker_samples;
	uint64_t worker_us_total;
	uint64_t worker_us_max;
};

// Disabled unless /data/BodyLinkCameraProbe.enable exists. The file contains
// "copy" to copy pixels or "dump" to log descriptor metadata only.
bool camera_probe_init();
void camera_probe_capture(const CameraFrameData *frame);
void camera_probe_shutdown();
CameraProbeStats camera_probe_stats();

} // namespace bodylink
