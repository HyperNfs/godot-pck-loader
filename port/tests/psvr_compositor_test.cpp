// Host test of the actual output owner, with failing lease/SDK/reprojection calls.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include "../engine/mesa/psvr_display.h"
#include "../engine/ps4/psvr/compositor.h"
#include "../engine/ps4/psvr/reproj.h"
#include "../engine/ps4/psvr/compositor.cpp"

struct Failures {
    bool lease, resolution, allocation, mapping, registration, start, stop;
    bool status, flip, stall, unregistration, unmapping, release, checkpoint;
    bool symbol, mode, mode_stall, restore, submit;
} fail{};
static bool leased, allocated, registered, dirty, running;
static void *mapping, *owner;
static bool (*stop_callback)(void *);
static uint32_t first_index = 5, width = 1920, height = 1080;
static uint64_t rate = 13, clock_us;
static int current = 0, pending, gpu_pending, blanks, starts, leases, unmaps;
static std::vector<std::string> events;
static_assert(PSVR_EYE_WIDTH == 1152 && PSVR_EYE_HEIGHT == 1296, "Use 1.2x supersampling, without enlarging native scanout");
constexpr size_t INPUT_END = 0x2000000 + size_t(PSVR_EYE_WIDTH) * PSVR_EYE_HEIGHT * 4 * 4;
constexpr size_t SIZE = (INPUT_END + 64 + 0x1fffff) & ~size_t(0x1fffff);
static_assert(SIZE == 0x3800000, "Supersampled native inputs/labels fit a bounded 56 MiB allocation");
static int switches, restores, submissions;
static std::vector<uint64_t *> labels;
static std::vector<size_t> offsets;
static std::vector<bool> submitted_bgra;

static int configure(int video, uint32_t index, const VideoMode *mode, const void *, uint32_t size, uint32_t options_size)
{
    assert(leased && !running && current == -1 && !pending && video == 23 && index == 0);
    assert(size == 32 && mode->size == size && options_size == 16);
    if (mode->refresh_rate == 13) {
        ++switches; width = 1920; height = 1080; rate = 13;
        assert(mode->resolution == 0xFFFFFFFFC1FFFFFFull);
        return fail.mode ? -1 : 0;
    }
    ++restores;
    assert(mode->refresh_rate == UINT64_MAX && mode->resolution == UINT64_MAX && !allocated && !registered);
    if (fail.restore) return -1;
    width = 1920; height = 1080; rate = 8;
    return 0;
}
extern "C" int32_t sceKernelDlsym(int32_t module, const char *name, void **out)
{
    assert(module == 12 && std::strcmp(name, "sceVideoOutConfigureOutputMode_") == 0);
    if (fail.symbol) return -1;
    *out = (void *)configure;
    return 0;
}

void log_printf(const char *, ...) {}

extern "C" bool godot_psvr_acquire_display(void *context, bool (*stop)(void *), int32_t *video, uint32_t *first)
{
    ++leases;
    if (fail.lease || leased)
        return false;
    assert(context && stop && video && first);
    owner = context; stop_callback = stop; leased = true;
    *video = 23; *first = first_index;
    events.push_back("acquire");
    return true;
}
extern "C" bool godot_psvr_release_display(void *context)
{
    assert(leased && context == owner);
    if (!stop_callback(context))
        return false;
    assert(!allocated && !mapping && !registered && !dirty);
    leased = false; owner = nullptr; stop_callback = nullptr;
    events.push_back("release lease");
    return true;
}
extern "C" int32_t sceVideoOutGetResolutionStatus(int32_t video, OrbisVideoOutResolutionStatus *s)
{
    assert(leased && video == 23);
    if (fail.resolution) return -1;
    s->width = width; s->height = height;
    s->refreshRate = fail.mode_stall && switches && !restores ? 8 : rate;
    return 0;
}
extern "C" int32_t sceVideoOutGetFlipStatus(int32_t video, OrbisVideoOutFlipStatus *s)
{
    assert(leased && video == 23);
    if (fail.status) return -1;
    if (!fail.stall) {
        gpu_pending = 0;
        if (pending) { pending = 0; current = -1; }
    }
    s->numFlipPending = pending; s->numGpuFlipPending = gpu_pending; s->currentBuffer = current;
    return 0;
}
extern "C" int32_t sceVideoOutSubmitFlip(int32_t video, int32_t index, uint32_t mode, int64_t)
{
    assert(leased && video == 23 && index == -1 && mode == ORBIS_VIDEO_OUT_FLIP_VSYNC);
    assert(!running && pending == 0 && gpu_pending == 0);
    if (fail.flip) return -1;
    ++blanks; pending = 1;
    events.push_back("blank");
    return 0;
}
extern "C" uint64_t sceKernelGetProcessTime(void) { return clock_us; }
extern "C" int32_t sceKernelUsleep(uint32_t us) { clock_us += us; return 0; }
extern "C" int32_t sceGnmSubmitDone(void) { return fail.checkpoint ? -1 : 0; }
extern "C" size_t sceKernelGetDirectMemorySize(void) { return 1ull << 32; }
extern "C" int sceKernelAllocateDirectMemory(off_t, off_t, size_t size, size_t align, int32_t type, off_t *physical)
{
    assert(leased && !allocated && current == -1 && !pending);
    assert(size == SIZE && align == 0x200000 && type == 3);
    if (fail.allocation) return -1;
    allocated = true; *physical = 0x400000;
    events.push_back("allocate");
    return 0;
}
extern "C" int sceKernelMapDirectMemory(void **ptr, size_t size, int32_t prot, int32_t flags, off_t physical, size_t align)
{
    assert(allocated && !mapping && size == SIZE && prot == 0x33 && flags == 0);
    assert(physical == 0x400000 && align == 0x200000);
    if (fail.mapping) return -1;
    mapping = std::malloc(size); assert(mapping);
    std::memset(mapping, 0xcc, size);
    *ptr = mapping;
    events.push_back("map");
    return 0;
}
extern "C" int32_t sceVideoOutRegisterBuffers(int32_t video, int32_t first, void *const *buffers, int32_t count,
                                               const OrbisVideoOutBufferAttribute *a)
{
    assert(leased && allocated && mapping && !registered && current == -1 && pending == 0);
    assert(video == 23 && first == (int32_t)first_index && count == 2);
    assert(buffers[0] == mapping && buffers[1] == (char *)mapping + 0x1000000);
    assert(((char *)mapping)[0] == 0 && ((char *)mapping)[SIZE - 1] == 0);
    assert((uint32_t)a->format == 0x80000000 && a->tmode == 0 && a->aspect == 0);
    assert(a->width == 1920 && a->height == 1080 && a->pixelPitch == 1920);
    assert(a->reserved[0] == 7 && a->reserved[1] == 0);
    if (fail.registration) return -1;
    registered = true;
    events.push_back("register");
    return 2; // Deliberately different from first_index.
}
bool reproj_start(int module, int video, int first)
{
    assert(module == 11 && video == 23 && first == (int)first_index && registered);
    ++starts; dirty = true;
    if (fail.start) return false;
    running = true; current = first;
    events.push_back("start");
    return true;
}
void gnm_texture_linear_bgra(GnmTexture *texture, const void *base, uint32_t width, uint32_t height, uint32_t pitch)
{
    assert(width == PSVR_EYE_WIDTH && height == PSVR_EYE_HEIGHT && pitch == width);
    size_t offset = (const char *)base - (const char *)mapping;
    assert(offset >= 0x2000000 && offset + width * height * 4 <= INPUT_END);
    texture->dw[0] = (uint32_t)offset;
    texture->dw[3] = 1; // All SDK inputs must use the proven BGRA descriptor.
}
int reproj_submit_stereo(const GnmTexture *left, const GnmTexture *right, const float *, const float *, const ReprojPose *, uint64_t *label)
{
    assert(running && mapping && *label == 0);
    const size_t label_offset = (const char *)label - (const char *)mapping;
    assert(label_offset >= INPUT_END && label_offset + sizeof(*label) <= SIZE);
    assert(right->dw[0] == left->dw[0] + PSVR_EYE_WIDTH * PSVR_EYE_HEIGHT * 4);
    ++submissions; *label = 1;
    assert(left->dw[3] == right->dw[3]);
    submitted_bgra.push_back(left->dw[3] != 0);
    labels.push_back(label); offsets.push_back(left->dw[0]);
    return fail.submit ? -1 : 0;
}
bool reproj_active() { return running; }
bool reproj_stop()
{
    assert(dirty && registered && mapping);
    if (fail.stop) return false;
    dirty = running = false;
    labels.clear(); offsets.clear();
    events.push_back("stop");
    return true;
}
extern "C" int32_t sceVideoOutUnregisterBuffers(int32_t video, int group)
{
    assert(leased && registered && !dirty && !running && current == -1 && pending == 0 && gpu_pending == 0);
    assert(video == 23 && group == 2);
    if (fail.unregistration) return -1;
    registered = false;
    events.push_back("unregister");
    return 0;
}
extern "C" int sceKernelMunmap(void *ptr, size_t size)
{
    assert(leased && allocated && !registered && !dirty && mapping == ptr && size == SIZE);
    if (fail.unmapping) return -1;
    std::free(mapping); mapping = nullptr; ++unmaps;
    events.push_back("unmap");
    return 0;
}
extern "C" int sceKernelReleaseDirectMemory(off_t physical, size_t size)
{
    assert(leased && allocated && !mapping && !registered && !dirty && physical == 0x400000 && size == SIZE);
    if (fail.release) return -1;
    allocated = false;
    events.push_back("free");
    return 0;
}

static void clean()
{
    fail = {};
    assert(psvr_compositor_stop() && psvr_compositor_stop());
    assert(!psvr_compositor_active() && !leased && !allocated && !mapping && !registered && !dirty);
}
static void reset()
{
    clean();
    width = 1920; height = 1080; rate = 13; first_index = 5;
    current = pending = gpu_pending = blanks = starts = leases = unmaps = 0; clock_us = 0;
    events.clear();
    switches = restores = submissions = 0;
}
int main()
{
    reset();
    assert(!psvr_compositor_start(-1) && leases == 0);
    for (auto flag : {&Failures::lease, &Failures::resolution, &Failures::allocation, &Failures::mapping,
                      &Failures::registration, &Failures::start, &Failures::status, &Failures::flip,
                      &Failures::stall, &Failures::checkpoint}) {
        reset(); fail.*flag = true;
        assert(!psvr_compositor_start(11) && !psvr_compositor_active());
        clean();
    }
    for (int invalid_mode = 0; invalid_mode < 5; ++invalid_mode) {
        reset();
        if (invalid_mode == 0) rate = 8; // Ordinary TV, not a VR rate.
        if (invalid_mode == 1) width = 3840;
        if (invalid_mode == 2) height = 720;
        if (invalid_mode == 3) first_index = 15;
        if (invalid_mode == 4) first_index = 0;
        assert(!psvr_compositor_start(11) && !leased && !allocated && blanks == 0 && starts == 0 && current == 0);
        clean();
    }
    for (uint64_t refresh : {13, 35}) {
        reset(); rate = refresh;
        assert(psvr_compositor_start(11) && psvr_compositor_active());
        assert(!psvr_compositor_start(11) && psvr_compositor_active() && leases == 1);
        int wrong_owner;
        assert(!stop_callback(&wrong_owner));
        clean();
        assert(rate == refresh && blanks == 2 && unmaps == 1);
        assert((events == std::vector<std::string>{"acquire", "blank", "allocate", "map", "register", "start",
                                                  "stop", "blank", "unregister", "unmap", "free", "release lease"}));
    }
    for (auto flag : {&Failures::stop, &Failures::status, &Failures::flip, &Failures::stall,
                      &Failures::unregistration, &Failures::unmapping, &Failures::release, &Failures::checkpoint}) {
        reset(); assert(psvr_compositor_start(11));
        fail.*flag = true;
        assert(!psvr_compositor_stop() && leased && allocated);
        assert(!psvr_compositor_start(11)); // Failed stop never permits reuse.
        clean();
        assert(unmaps == 1); // Retrying release cannot unmap twice.
    }
    reset(); assert(psvr_compositor_start(11));
    current = -1; gpu_pending = 1; fail.stall = true;
    assert(!psvr_compositor_stop() && leased && registered && allocated); // Black is insufficient with GPU flips pending.
    clean();
    reset(); fail.start = fail.stop = true;
    assert(!psvr_compositor_start(11) && leased && registered && allocated);
    clean();
    reset(); fail.mapping = fail.release = true;
    assert(!psvr_compositor_start(11) && leased && allocated && !mapping);
    clean();
    reset(); assert(psvr_compositor_start(11));
    assert(godot_psvr_release_display(owner)); // Same callback used by WSI teardown.
    clean();
    for (auto flag : {&Failures::symbol, &Failures::mode, &Failures::mode_stall, &Failures::allocation,
                      &Failures::start}) {
        reset(); rate = 8; fail.*flag = true;
        assert(!psvr_compositor_start(11, 12));
        clean();
        assert(rate == 8 && !leased);
    }
    reset(); rate = 8;
    assert(psvr_compositor_start(11, 12) && switches == 1 && rate == 13);
    fail.restore = true;
    assert(!psvr_compositor_stop() && leased && !allocated && !psvr_compositor_active());
    assert(!psvr_compositor_start(11, 12));
    clean();
    assert(rate == 8 && restores >= 2 && unmaps == 1);

    reset(); assert(psvr_compositor_start(11));
    constexpr size_t eye_size = PSVR_EYE_WIDTH * PSVR_EYE_HEIGHT * 4;
    std::vector<uint8_t> left(eye_size, 0), right(eye_size, 0);
    for (size_t i = 0; i < eye_size; ++i) {
        left[i] = (uint8_t)(i * 13 + i / 257);
        right[i] = (uint8_t)(i * 31 + 17 + i / 131);
    }
    left[0] = 11; left[1] = 22; left[2] = 33; left[3] = 44;
    right[0] = 55; right[1] = 66; right[2] = 77; right[3] = 88;
    float uv[2][4]{}; ReprojPose pose{};
    assert(!psvr_compositor_submit(left.data(), nullptr, eye_size, false, uv, &pose));
    assert(!psvr_compositor_submit(left.data(), right.data(), eye_size - 1, false, uv, &pose));
    assert(psvr_compositor_submit(left.data(), right.data(), eye_size, false, uv, &pose));
    auto pixels = (uint8_t *)mapping + offsets[0];
    for (size_t i = 0; i < eye_size; i += 4) {
        for (int eye = 0; eye < 2; ++eye) {
            const auto &source = eye ? right : left;
            const auto *pixel = pixels + eye * eye_size + i;
            assert(pixel[0] == source[i + 2] && pixel[1] == source[i + 1]);
            assert(pixel[2] == source[i] && pixel[3] == source[i + 3]);
        }
    }
    assert(submitted_bgra.back());
    assert(psvr_compositor_submit(left.data(), right.data(), eye_size, true, uv, &pose));
    assert(labels[0] != labels[1] && offsets[0] != offsets[1]);
    assert(std::memcmp((uint8_t *)mapping + offsets[1], left.data(), eye_size) == 0);
    assert(std::memcmp((uint8_t *)mapping + offsets[1] + eye_size, right.data(), eye_size) == 0);
    assert(submitted_bgra.back());
    left[0] = 99;
    assert(psvr_compositor_submit(left.data(), right.data(), eye_size, true, uv, &pose) && submissions == 2);
    assert(pixels[0] == 33); // Both slots busy: no write, no submission.
    *labels[0] = 0; // SDK retirement of the obsolete input, not an app-generated fence.
    assert(psvr_compositor_submit(nullptr, nullptr, 0, true, uv, &pose) && submissions == 3);
    assert(offsets[2] == offsets[0] && pixels[0] == 0 && pixels[eye_size] == 0);
    *labels[1] = 0;
    fail.submit = true;
    assert(!psvr_compositor_submit(left.data(), right.data(), eye_size, true, uv, &pose));
    clean();
    std::puts("PASS: compositor lease, reversible default-mode request, retired stereo slots, full-image vector RGBA-to-BGRA matches scalar reference, BGRA copies, black copies and cleanup retries");
}
