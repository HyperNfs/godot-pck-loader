// SPDX-License-Identifier: MIT
#ifndef GODOT_PS4_PSVR_DISPLAY_H
#define GODOT_PS4_PSVR_DISPLAY_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
// Render-thread only, between frames with rendering quiescent. Never open a second VideoOut.
// Acquisition drains GPU work and pending TV flips, then suppresses TV presents.
// Finish compositor startup (or release on failure) before allowing another frame.
// This leases ONLY VideoOut, never swapchain images. Eye textures need a separate
// synchronized lifetime; the compositor must not sample the TV swapchain images.
// The callback must stop reprojection, unregister its output group, restore the TV
// mode if changed, and release its buffers. Failure keeps exclusive ownership.
// context must remain alive until release or swapchain destruction completes.
bool godot_psvr_acquire_display(void *context, bool (*stop)(void *), int32_t *video, uint32_t *first_index);
bool godot_psvr_release_display(void *context);
// Reports whether exactly one unleased scanout is available; does not acquire it.
bool godot_psvr_display_available(void);
#ifdef __cplusplus
}
#endif
#endif
