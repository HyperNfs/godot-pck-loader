// SPDX-License-Identifier: MIT
#ifndef PSVR_IMAGE_DESCRIPTOR_H
#define PSVR_IMAGE_DESCRIPTOR_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Requires a live image view from our pinned RADV device, not an arbitrary handle.
// Copies the native sampled-image descriptor only; no ownership or synchronization.
// Failure leaves the caller's descriptor unchanged.
bool godot_psvr_copy_texture_descriptor(uint64_t p_image_view, uint32_t p_descriptor[8]);

#ifdef __cplusplus
}
#endif
#endif
