// SPDX-License-Identifier: MIT
#include "compositor.h"

#include <string.h>
#include <orbis/GnmDriver.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>

#include "../../mesa/psvr_display.h"
#include "log.h"
#include "reproj.h"

namespace {
constexpr size_t BUFFER_SIZE = 0x1000000; // Prototype's conservative tiled 1080p allocation.
constexpr size_t ALIGNMENT = 0x200000;
constexpr size_t EYE_SIZE = PSVR_EYE_WIDTH * PSVR_EYE_HEIGHT * 4;
constexpr size_t LABEL_OFFSET = BUFFER_SIZE * 2 + EYE_SIZE * 4;
constexpr size_t TOTAL_SIZE = (LABEL_OFFSET + 64 + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
struct VideoMode {
    uint32_t size;
    uint8_t encoding, range, colorimetry, depth;
    uint64_t refresh_rate, resolution;
    uint8_t reserved[8];
};
static_assert(sizeof(VideoMode) == 0x20, "VideoOut mode ABI");
using ConfigureMode = int (*)(int32_t, uint32_t, const VideoMode *, const void *, uint32_t, uint32_t);
struct Compositor {
    bool leased = false;
    bool started = false;
    bool reprojection_attempted = false;
    bool black_pending = false;
    bool restore_mode = false;
    ConfigureMode configure = nullptr;
    OrbisVideoOutResolutionStatus original_mode{};
    int32_t video = -1;
    int group = -1;
    void *memory = nullptr;
    off_t physical = 0;
    size_t size = 0;
    unsigned next_slot = 0;
};
Compositor state;

bool wait_mode(uint32_t width, uint32_t height, uint64_t rate)
{
    const uint64_t deadline = sceKernelGetProcessTime() + 2000000;
    do {
        OrbisVideoOutResolutionStatus current{};
        if (sceVideoOutGetResolutionStatus(state.video, &current) == 0 &&
            current.width == width && current.height == height && current.refreshRate == rate)
            return true;
        if (sceGnmSubmitDone() != 0)
            break;
        sceKernelUsleep(20000);
    } while (sceKernelGetProcessTime() < deadline);
    return false;
}

bool configure_mode(bool vr)
{
    VideoMode mode;
    memset(&mode, 0xff, sizeof(mode));
    mode.size = sizeof(mode);
    if (vr) {
        mode.refresh_rate = 13; // 119.88 Hz, matching the native prototype.
        mode.resolution = 0xFFFFFFFFC1FFFFFFull;
    }
    int rc = state.configure(state.video, 0, &mode, nullptr, sizeof(mode), 0x10);
    if (rc < 0) {
        uint8_t options[0x10]{};
        rc = state.configure(state.video, 0, &mode, options, sizeof(mode), sizeof(options));
    }
    LOG("compositor: configure %s -> 0x%08x", vr ? "VR" : "default TV request", (unsigned)rc);
    if (rc < 0)
        return false;
    return vr ? wait_mode(1920, 1080, 13) :
        wait_mode(state.original_mode.width, state.original_mode.height, state.original_mode.refreshRate);
}

// An empty flip queue does NOT mean the last buffer is no longer being scanned.
// Blank the output and confirm it before releasing either TV or VR images.
bool park_output()
{
    const uint64_t deadline = sceKernelGetProcessTime() + 2000000;
    do {
        OrbisVideoOutFlipStatus status{};
        if (sceVideoOutGetFlipStatus(state.video, &status) != 0)
            break;
        const bool drained = status.numFlipPending == 0 && status.numGpuFlipPending == 0;
        if (drained && status.currentBuffer == -1) {
            state.black_pending = false;
            return true;
        }
        if (drained && !state.black_pending) {
            if (sceVideoOutSubmitFlip(state.video, -1, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0) != 0)
                break;
            state.black_pending = true;
        }
        if (sceGnmSubmitDone() != 0)
            break;
        sceKernelUsleep(16000);
    } while (sceKernelGetProcessTime() < deadline);
    LOG("compositor: could not confirm blank scanout; retaining display ownership");
    return false;
}

bool cleanup(void *context)
{
    if (context != &state)
        return false;
    if (state.reprojection_attempted) {
        if (!reproj_stop())
            return false;
        state.reprojection_attempted = false;
        state.started = false;
    }
    if ((state.group >= 0 || state.black_pending) && !park_output())
        return false;
    if (state.group >= 0) {
        const int rc = sceVideoOutUnregisterBuffers(state.video, state.group);
        if (rc != 0) {
            LOG("compositor: unregister group %d failed 0x%08x", state.group, (unsigned)rc);
            return false;
        }
        state.group = -1;
    }
    if (state.memory) {
        const int rc = sceKernelMunmap(state.memory, state.size);
        if (rc != 0) {
            LOG("compositor: unmap outputs failed 0x%08x", (unsigned)rc);
            return false;
        }
        state.memory = nullptr;
    }
    if (state.size) {
        const int rc = sceKernelReleaseDirectMemory(state.physical, state.size);
        if (rc != 0) {
            LOG("compositor: release outputs failed 0x%08x", (unsigned)rc);
            return false;
        }
        state.size = 0;
    }
    if (state.restore_mode && !configure_mode(false)) {
        LOG("compositor: TV mode restoration incomplete; retaining display lease");
        return false;
    }
    state = {};
    return true;
}

bool initialize(int module, uint32_t first, int videoout_module)
{
    if (first == 0 || first > 14 ||
        sceVideoOutGetResolutionStatus(state.video, &state.original_mode) != 0)
        return false;
    const auto &original = state.original_mode;
    const bool already_vr = original.width == 1920 && original.height == 1080 &&
        (original.refreshRate == 13 || original.refreshRate == 35);
    if (!already_vr) {
        if (!original.width || !original.height || videoout_module < 0 ||
            sceKernelDlsym(videoout_module, "sceVideoOutConfigureOutputMode_", (void **)&state.configure) != 0 || !state.configure) {
            LOG("compositor: no verified mode-switch function; TV mode was not changed");
            return false;
        }
    }
    if (!park_output())
        return false;
    if (!already_vr) {
        // shortcut: WSI's fresh handle uses Any/default; capture explicit requests if custom mode callers are added.
        state.restore_mode = true; // Even a failed configure can have changed the output.
        if (!configure_mode(true))
            return false;
    }

    int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), TOTAL_SIZE, ALIGNMENT, 3, &state.physical);
    if (rc != 0) {
        LOG("compositor: allocate outputs failed 0x%08x", (unsigned)rc);
        return false;
    }
    state.size = TOTAL_SIZE;
    rc = sceKernelMapDirectMemory(&state.memory, state.size, 0x33, 0, state.physical, ALIGNMENT);
    if (rc != 0) {
        state.memory = nullptr;
        LOG("compositor: map outputs failed 0x%08x", (unsigned)rc);
        return false;
    }
    memset(state.memory, 0, state.size);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    void *buffers[2] = {state.memory, (char *)state.memory + BUFFER_SIZE};
    OrbisVideoOutBufferAttribute attribute{};
    attribute.format = (int32_t)0x80000000; // A8R8G8B8 sRGB.
    attribute.tmode = 0; // Tiled, unlike TV swapchain images.
    attribute.width = attribute.pixelPitch = 1920;
    attribute.height = 1080;
    attribute.reserved[0] = 7;
    rc = sceVideoOutRegisterBuffers(state.video, (int32_t)first, buffers, 2, &attribute);
    if (rc < 0) {
        LOG("compositor: register outputs failed 0x%08x", (unsigned)rc);
        return false;
    }
    state.group = rc;
    state.reprojection_attempted = true;
    if (!reproj_start(module, state.video, (int)first))
        return false;
    state.started = true;
    LOG("compositor: borrowed VideoOut %d, output indices %u/%u, group %d", state.video, first, first + 1, state.group);
    return true;
}
} // namespace

bool psvr_compositor_start(int hmd_module, int videoout_module)
{
    if (hmd_module < 0 || state.leased)
        return false;
    int32_t video = -1;
    uint32_t first = 0;
    if (!godot_psvr_acquire_display(&state, cleanup, &video, &first))
        return false;
    state.leased = true;
    state.video = video;
    if (initialize(hmd_module, first, videoout_module))
        return true;
    if (!psvr_compositor_stop())
        LOG("compositor: startup rollback incomplete; keep modules alive and retry stop");
    return false;
}

bool psvr_compositor_submit(const uint8_t *left, const uint8_t *right, size_t bytes, bool bgra,
                            const float uv[2][4], const ReprojPose *pose)
{
    if (!psvr_compositor_active() || !uv || !pose || (left == nullptr) != (right == nullptr) ||
        (left && bytes != EYE_SIZE))
        return false;
    auto labels = (uint64_t *)((char *)state.memory + LABEL_OFFSET);
    unsigned slot = state.next_slot;
    if (__atomic_load_n(&labels[slot], __ATOMIC_ACQUIRE) != 0) {
        slot ^= 1;
        // SDK retains its current input for repeated reprojection. Drop, never overwrite.
        if (__atomic_load_n(&labels[slot], __ATOMIC_ACQUIRE) != 0)
            return true;
    }
    GnmTexture textures[2];
    const uint8_t *sources[2] = {left, right};
    for (unsigned eye = 0; eye < 2; ++eye) {
        auto dst = (uint8_t *)state.memory + BUFFER_SIZE * 2 + (slot * 2 + eye) * EYE_SIZE;
        if (!sources[eye]) {
            memset(dst, 0, EYE_SIZE);
        } else if (bgra) {
            memcpy(dst, sources[eye], EYE_SIZE);
        } else {
            // SDK reprojection requires BGRA storage; convert four pixels together, not descriptor selectors.
            typedef uint32_t Pixels __attribute__((vector_size(16)));
            static_assert(EYE_SIZE % sizeof(Pixels) == 0, "Stereo inputs must contain complete pixel vectors");
            for (size_t p = 0; p < EYE_SIZE; p += sizeof(Pixels)) {
                Pixels pixels;
                memcpy(&pixels, sources[eye] + p, sizeof(pixels));
                pixels = (pixels & 0xff00ff00u) | ((pixels & 0xffu) << 16) | ((pixels >> 16) & 0xffu);
                memcpy(dst + p, &pixels, sizeof(pixels));
            }
        }
        gnm_texture_linear_bgra(&textures[eye], dst, PSVR_EYE_WIDTH, PSVR_EYE_HEIGHT, PSVR_EYE_WIDTH);
    }
    // Normal-running retirement was verified against the console's 11.00 HMD module:
    // its worker clears obsolete labels AFTER its own compute-completion wait.
    if (reproj_submit_stereo(&textures[0], &textures[1], uv[0], uv[1], pose, &labels[slot]) != 0)
        return false;
    state.next_slot = slot ^ 1;
    return true;
}

bool psvr_compositor_stop()
{
    return !state.leased || godot_psvr_release_display(&state);
}

bool psvr_compositor_active()
{
    return state.started && reproj_active();
}
