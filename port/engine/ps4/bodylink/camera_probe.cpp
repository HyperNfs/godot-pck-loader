#include "camera_probe.h"

#include <atomic>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "../psvr/camera_frame.h"

#ifdef __ORBIS__
#include <orbis/libkernel.h>
#else
#ifndef BODYLINK_PROBE_HOST_TEST
#define BODYLINK_PROBE_HOST_TEST 1
#endif
#endif

#ifdef BODYLINK_PROBE_HOST_TEST
#define LOG(...)                                                                                                     \
	do {                                                                                                         \
		fprintf(stderr, __VA_ARGS__);                                                                        \
		fprintf(stderr, "\n");                                                                               \
	} while (0)
#else
#include "../psvr/log.h"
#endif

#ifndef BODYLINK_PROBE_ROOT
#define BODYLINK_PROBE_ROOT "/data/BodyLinkCameraProbe"
#endif

#define PROBE_ROOT BODYLINK_PROBE_ROOT
#define PROBE_ENABLE PROBE_ROOT ".enable"
#define PROBE_STOP PROBE_ROOT ".stop"

namespace bodylink {
namespace {

constexpr int kMaxViews = 2;
constexpr int kMaxLevels = 4;
constexpr int kSlots = 4;
constexpr uint32_t kSampleEvery = 30;
constexpr uint32_t kMaxSaved = 12;
constexpr size_t kMaxPlane = 512 * 1024;

struct ViewInfo {
	bool valid = false;
	uint32_t device = 0;
	uint32_t level = 0;
	uint32_t status = 0;
	uint32_t format = 0;
	uint32_t x = 0;
	uint32_t y = 0;
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t frame_size = 0;
	uint32_t stride = 0;
	uint32_t bytes_per_pixel = 0;
	uint32_t copied = 0;
	bool truncated = false;
	uintptr_t pointer = 0;
	uintptr_t garlic_pointer = 0;
	uint64_t meta_frame = 0;
	uint64_t meta_timestamp = 0;
	uint32_t level_size[kMaxLevels] = {};
	uint32_t level_format[kMaxLevels] = {};
	uintptr_t level_pointer[kMaxLevels] = {};
};

struct Slot {
	std::atomic<int> state; // 0 free, 1 producer, 2 ready, 3 worker
	uint32_t seq = 0;
	uint32_t view_count = 0;
	uint32_t read_mode = 0;
	uint32_t meta_mode = 0;
	uint64_t capture_us = 0;
	ViewInfo views[kMaxViews];
	uint8_t data[kMaxViews][kMaxPlane];
};

Slot g_slots[kSlots];
std::atomic<bool> g_enabled{false};
std::atomic<int> g_mode{0}; // 0 dump metadata, 1 copy pixels
std::atomic<uint64_t> g_frames_seen{0};
std::atomic<uint64_t> g_samples{0};
std::atomic<uint64_t> g_valid_samples{0};
std::atomic<uint64_t> g_pixel_samples{0};
std::atomic<uint64_t> g_dropped{0};
std::atomic<uint64_t> g_invalid{0};
std::atomic<uint64_t> g_overruns{0};
std::atomic<uint64_t> g_truncated{0};
std::atomic<uint64_t> g_bytes_copied{0};
std::atomic<uint64_t> g_copy_us_total{0};
std::atomic<uint64_t> g_copy_us_max{0};
std::atomic<uint64_t> g_worker_samples{0};
std::atomic<uint64_t> g_worker_us_total{0};
std::atomic<uint64_t> g_worker_us_max{0};
pthread_t g_thread;
bool g_thread_started = false;
bool g_initialized = false;
uint32_t g_saved = 0;

uint64_t now_us()
{
#ifdef __ORBIS__
	return sceKernelGetProcessTime();
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
#endif
}

void sleep_us(unsigned us)
{
#ifdef __ORBIS__
	sceKernelUsleep(us);
#else
	usleep(us);
#endif
}

int read_mode()
{
	FILE *f = fopen(PROBE_ENABLE, "rb");
	if (!f)
		return -1;
	char buf[16] = {};
	const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	if (n == 0)
		return 0;
	return strncmp(buf, "copy", 4) == 0 ? 1 : 0;
}

void reset_stats()
{
	g_frames_seen = 0;
	g_samples = 0;
	g_valid_samples = 0;
	g_pixel_samples = 0;
	g_dropped = 0;
	g_invalid = 0;
	g_overruns = 0;
	g_truncated = 0;
	g_bytes_copied = 0;
	g_copy_us_total = 0;
	g_copy_us_max = 0;
	g_worker_samples = 0;
	g_worker_us_total = 0;
	g_worker_us_max = 0;
	g_saved = 0;
	for (Slot &slot : g_slots)
		slot.state.store(0, std::memory_order_relaxed);
}

int acquire_slot()
{
	for (int i = 0; i < kSlots; ++i) {
		int expected = 0;
		if (g_slots[i].state.compare_exchange_strong(expected, 1, std::memory_order_acq_rel,
				std::memory_order_relaxed))
			return i;
	}
	return -1;
}

bool prepare_view(const CameraFrameData *frame, uint32_t device, bool copy_pixels, Slot *slot, ViewInfo *view)
{
	view->device = device;
	view->status = frame->status[device];
	view->meta_frame = frame->meta.frame[device];
	view->meta_timestamp = frame->meta.timestamp[device];
	for (int level = 0; level < kMaxLevels; ++level) {
		view->level_size[level] = frame->plane_size[device][level];
		view->level_format[level] = frame->meta.format[device][level];
		view->level_pointer[level] = (uintptr_t)frame->plane[device][level];
	}

	if (view->status != 1)
		return false;

	int chosen = -1;
	for (int level = 0; level < kMaxLevels; ++level) {
		const CameraFramePosition &candidate = frame->position[device][level];
		if (frame->plane[device][level] && frame->plane_size[device][level] > 0 && candidate.width &&
				candidate.height) {
			chosen = level;
			break;
		}
	}
	if (chosen < 0)
		return false;

	const CameraFramePosition &pos = frame->position[device][chosen];
	const uint64_t pixels = (uint64_t)pos.width * pos.height;
	if (pixels == 0 || pixels > UINT32_MAX)
		return false;

	const uint32_t size = frame->plane_size[device][chosen];
	view->level = (uint32_t)chosen;
	view->format = frame->meta.format[device][chosen];
	view->x = pos.x;
	view->y = pos.y;
	view->width = pos.width;
	view->height = pos.height;
	view->frame_size = size;
	view->pointer = (uintptr_t)frame->plane[device][chosen];
	view->garlic_pointer = (uintptr_t)frame->garlic_plane[device][chosen];
	if (size % pixels == 0)
		view->bytes_per_pixel = (uint32_t)(size / pixels);
	if (size % pos.height == 0)
		view->stride = size / pos.height;

	const size_t copy_size = size < kMaxPlane ? size : kMaxPlane;
	if (copy_pixels) {
		if (size > kMaxPlane) {
			view->truncated = true;
			g_truncated.fetch_add(1, std::memory_order_relaxed);
		}
		memcpy(slot->data[device], frame->plane[device][chosen], copy_size);
		view->copied = (uint32_t)copy_size;
		g_bytes_copied.fetch_add(copy_size, std::memory_order_relaxed);
	}
	view->valid = true;
	return true;
}

void save_raw(const Slot *slot, const ViewInfo &view)
{
	char path[256];
	snprintf(path, sizeof(path), PROBE_ROOT "/frames/%06u_dev%u_lvl%u.raw", slot->seq, view.device, view.level);
	FILE *f = fopen(path, "wb");
	if (!f) {
		LOG("BodyLink camera probe: cannot create %s", path);
		return;
	}
	const size_t wrote = fwrite(slot->data[view.device], 1, view.copied, f);
	fclose(f);
	if (wrote != view.copied)
		LOG("BodyLink camera probe: short write %s (%u/%u)", path, (unsigned)wrote, view.copied);
}

void save_pgm(const Slot *slot, const ViewInfo &view)
{
	if (view.format != 1 || view.bytes_per_pixel != 2 || view.stride == 0 || view.copied < view.stride ||
			(uint64_t)view.width * 2 > view.stride)
		return;
	const uint32_t rows = view.copied / view.stride;
	if (rows == 0)
		return;
	char path[256];
	snprintf(path, sizeof(path), PROBE_ROOT "/frames/%06u_dev%u_lvl%u.pgm", slot->seq, view.device, view.level);
	FILE *f = fopen(path, "wb");
	if (!f)
		return;
	fprintf(f, "P5\n%u %u\n65535\n", view.width, rows);
	for (uint32_t row = 0; row < rows; ++row) {
		const uint8_t *line = slot->data[view.device] + (size_t)row * view.stride;
		for (uint32_t col = 0; col < view.width; ++col) {
			const uint16_t value = ((const uint16_t *)line)[col];
			fputc((value >> 8) & 0xff, f);
			fputc(value & 0xff, f);
		}
	}
	fclose(f);
}

const char *format_name(uint32_t format)
{
	switch (format) {
		case 0: return "YUV422";
		case 1: return "RAW16";
		case 2: return "RAW8";
		case 3: return "Y16";
		case 4: return "Y8";
		case 0x10: return "NO_USE";
		default: return "UNKNOWN";
	}
}

void log_view(FILE *log, const Slot *slot, const ViewInfo &view)
{
	fprintf(log,
			"  dev=%u valid=%d status=%u level=%u fmt=%u(%s) pos=%u,%u size=%ux%u frame=%u bpp=%u stride=%u "
			"copied=%u trunc=%d ptr=0x%llx garlic=0x%llx meta_frame=%llu ts=%llu\n",
			view.device, view.valid ? 1 : 0, view.status, view.level, view.format, format_name(view.format), view.x, view.y, view.width,
			view.height, view.frame_size, view.bytes_per_pixel, view.stride, view.copied, view.truncated ? 1 : 0,
			(unsigned long long)view.pointer, (unsigned long long)view.garlic_pointer,
			(unsigned long long)view.meta_frame, (unsigned long long)view.meta_timestamp);
	fprintf(log, "    levels:");
	for (int level = 0; level < kMaxLevels; ++level)
		fprintf(log, " [%d fmt=%u size=%u ptr=0x%llx]", level, view.level_format[level], view.level_size[level],
				(unsigned long long)view.level_pointer[level]);
	fprintf(log, "\n");

	if (view.copied == 0)
		return;
	uint8_t bmin = 255, bmax = 0;
	uint16_t wmin = 0xffff, wmax = 0;
	uint64_t bsum = 0, wsum = 0, nonzero = 0;
	const uint8_t *data = slot->data[view.device];
	for (uint32_t i = 0; i < view.copied; ++i) {
		const uint8_t v = data[i];
		if (v < bmin)
			bmin = v;
		if (v > bmax)
			bmax = v;
		bsum += v;
		if (v)
			++nonzero;
	}
	const uint32_t words = view.copied / 2;
	for (uint32_t i = 0; i < words; ++i) {
		const uint16_t v = ((const uint16_t *)data)[i];
		if (v < wmin)
			wmin = v;
		if (v > wmax)
			wmax = v;
		wsum += v;
	}
	fprintf(log, "    stats: bytes min=%u max=%u mean=%.2f nonzero=%llu; words min=%u max=%u mean=%.2f\n", bmin,
			bmax, view.copied ? (double)bsum / view.copied : 0.0, (unsigned long long)nonzero, wmin, wmax,
			words ? (double)wsum / words : 0.0);
}

void process_slot(Slot *slot, FILE *log)
{
	const uint64_t start = now_us();
	fprintf(log, "sample %u views=%u read_mode=0x%x meta_mode=%u copy_us=%llu\n", slot->seq, slot->view_count,
			slot->read_mode, slot->meta_mode, (unsigned long long)slot->capture_us);

	for (uint32_t i = 0; i < slot->view_count; ++i) {
		const ViewInfo &view = slot->views[i];
		log_view(log, slot, view);
		if (view.valid && view.copied && g_saved < kMaxSaved) {
			save_raw(slot, view);
			save_pgm(slot, view);
			++g_saved;
		}
	}
	fflush(log);

	const uint64_t elapsed = now_us() - start;
	g_worker_samples.fetch_add(1, std::memory_order_relaxed);
	g_worker_us_total.fetch_add(elapsed, std::memory_order_relaxed);
	uint64_t previous = g_worker_us_max.load(std::memory_order_relaxed);
	while (elapsed > previous && !g_worker_us_max.compare_exchange_weak(previous, elapsed, std::memory_order_relaxed)) {
	}
	slot->state.store(0, std::memory_order_release);
}

void *worker_thread(void *)
{
	mkdir(PROBE_ROOT, 0777);
	mkdir(PROBE_ROOT "/frames", 0777);
	char path[256];
	snprintf(path, sizeof(path), PROBE_ROOT "/probe.log");
	FILE *log = fopen(path, "wb");
	if (!log) {
		LOG("BodyLink camera probe: cannot create %s", path);
		g_enabled = false;
		return nullptr;
	}
	fprintf(log, "BodyLink PS4 camera probe; mode=%s; descriptor=%u; max_plane=%u; sample_every=%u\n",
			g_mode.load() ? "copy" : "dump", (unsigned)sizeof(CameraFrameData), (unsigned)kMaxPlane, kSampleEvery);
	fflush(log);

	for (;;) {
		if (!g_enabled.load(std::memory_order_acquire))
			break;
		if (access(PROBE_STOP, F_OK) == 0) {
			LOG("BodyLink camera probe: stop marker found");
			g_enabled = false;
			break;
		}
		bool did = false;
		for (Slot &slot : g_slots) {
			int expected = 2;
			if (slot.state.compare_exchange_strong(expected, 3, std::memory_order_acq_rel, std::memory_order_relaxed)) {
				process_slot(&slot, log);
				did = true;
			}
		}
		if (!did)
			sleep_us(10000);
	}

	// Drain samples produced just before shutdown.
	for (Slot &slot : g_slots) {
		int expected = 2;
		if (slot.state.compare_exchange_strong(expected, 3, std::memory_order_acq_rel, std::memory_order_relaxed))
			process_slot(&slot, log);
	}
	fprintf(log, "summary: seen=%llu samples=%llu valid=%llu pixels=%llu dropped=%llu invalid=%llu overruns=%llu "
				"truncated=%llu bytes=%llu copy_us_total=%llu copy_us_max=%llu worker=%llu worker_us_total=%llu worker_us_max=%llu\n",
			(unsigned long long)g_frames_seen.load(), (unsigned long long)g_samples.load(),
			(unsigned long long)g_valid_samples.load(), (unsigned long long)g_pixel_samples.load(),
			(unsigned long long)g_dropped.load(), (unsigned long long)g_invalid.load(),
			(unsigned long long)g_overruns.load(), (unsigned long long)g_truncated.load(),
			(unsigned long long)g_bytes_copied.load(),
			(unsigned long long)g_copy_us_total.load(), (unsigned long long)g_copy_us_max.load(),
			(unsigned long long)g_worker_samples.load(), (unsigned long long)g_worker_us_total.load(),
			(unsigned long long)g_worker_us_max.load());
	fflush(log);
	fclose(log);
	return nullptr;
}

} // namespace

bool camera_probe_init()
{
	if (g_initialized)
		return g_enabled.load();
	if (access(PROBE_STOP, F_OK) == 0)
		return false;
	const int mode = read_mode();
	if (mode < 0)
		return false;
	mkdir(PROBE_ROOT, 0777);
	mkdir(PROBE_ROOT "/frames", 0777);
	reset_stats();
	g_mode = mode;
	g_enabled = true;
	g_initialized = true;
	if (pthread_create(&g_thread, nullptr, worker_thread, nullptr) != 0) {
		g_enabled = false;
		g_initialized = false;
		LOG("BodyLink camera probe: worker create failed");
		return false;
	}
	g_thread_started = true;
	LOG("BodyLink camera probe enabled: mode=%s root=%s", mode ? "copy" : "dump", PROBE_ROOT);
	return true;
}

void camera_probe_capture(const CameraFrameData *frame)
{
	if (!g_enabled.load(std::memory_order_acquire))
		return;
	const uint64_t seen = g_frames_seen.fetch_add(1, std::memory_order_relaxed) + 1;
	if (seen % kSampleEvery != 0)
		return;
	if (!frame || frame->size != sizeof(*frame)) {
		g_invalid.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const int index = acquire_slot();
	if (index < 0) {
		g_dropped.fetch_add(1, std::memory_order_relaxed);
		return;
	}

	Slot &slot = g_slots[index];
	const uint64_t start = now_us();
	const uint64_t bytes_before = g_bytes_copied.load(std::memory_order_relaxed);
	slot.seq = (uint32_t)g_samples.fetch_add(1, std::memory_order_relaxed);
	slot.view_count = 0;
	slot.read_mode = frame->read_mode;
	slot.meta_mode = frame->meta.meta_mode;
	const bool copy_pixels = g_mode.load(std::memory_order_relaxed) != 0;
	for (uint32_t device = 0; device < 2; ++device) {
		if (prepare_view(frame, device, copy_pixels, &slot, &slot.views[slot.view_count]))
			++slot.view_count;
	}
	if (slot.view_count) {
		g_valid_samples.fetch_add(1, std::memory_order_relaxed);
		if (copy_pixels && g_bytes_copied.load(std::memory_order_relaxed) > bytes_before)
			g_pixel_samples.fetch_add(1, std::memory_order_relaxed);
	} else {
		g_invalid.fetch_add(1, std::memory_order_relaxed);
	}
	slot.capture_us = now_us() - start;
	g_copy_us_total.fetch_add(slot.capture_us, std::memory_order_relaxed);
	uint64_t previous = g_copy_us_max.load(std::memory_order_relaxed);
	while (slot.capture_us > previous &&
			!g_copy_us_max.compare_exchange_weak(previous, slot.capture_us, std::memory_order_relaxed)) {
	}
	slot.state.store(2, std::memory_order_release);
}

void camera_probe_shutdown()
{
	if (!g_initialized)
		return;
	g_enabled = false;
	if (g_thread_started) {
		pthread_join(g_thread, nullptr);
		g_thread_started = false;
	}
	const CameraProbeStats s = camera_probe_stats();
	LOG("BodyLink camera probe: seen=%llu samples=%llu valid=%llu pixels=%llu dropped=%llu invalid=%llu "
		"overruns=%llu truncated=%llu bytes=%llu copy_us=%llu/%llu worker=%llu/%llu",
		(unsigned long long)s.frames_seen, (unsigned long long)s.samples, (unsigned long long)s.valid_samples,
		(unsigned long long)s.pixel_samples, (unsigned long long)s.dropped, (unsigned long long)s.invalid,
		(unsigned long long)s.overruns, (unsigned long long)s.truncated, (unsigned long long)s.bytes_copied, (unsigned long long)s.copy_us_total,
		(unsigned long long)s.copy_us_max, (unsigned long long)s.worker_us_total,
		(unsigned long long)s.worker_us_max);
	g_initialized = false;
}

CameraProbeStats camera_probe_stats()
{
	CameraProbeStats s;
	s.frames_seen = g_frames_seen.load();
	s.samples = g_samples.load();
	s.valid_samples = g_valid_samples.load();
	s.pixel_samples = g_pixel_samples.load();
	s.dropped = g_dropped.load();
	s.invalid = g_invalid.load();
	s.overruns = g_overruns.load();
	s.truncated = g_truncated.load();
	s.bytes_copied = g_bytes_copied.load();
	s.copy_us_total = g_copy_us_total.load();
	s.copy_us_max = g_copy_us_max.load();
	s.worker_samples = g_worker_samples.load();
	s.worker_us_total = g_worker_us_total.load();
	s.worker_us_max = g_worker_us_max.load();
	return s;
}

} // namespace bodylink
