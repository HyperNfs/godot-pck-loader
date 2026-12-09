// SPDX-License-Identifier: MIT
// This bridge is compiled against the SAME pinned RADV headers/config as our ICD.
#include "../ps4/psvr_image_descriptor.h"
#include "radv_image_view.h"
#include <string.h>

bool godot_psvr_copy_texture_descriptor(uint64_t p_image_view, uint32_t p_descriptor[8]) {
    if (!p_image_view || !p_descriptor) {
        return false;
    }
    const struct radv_image_view *view = radv_image_view_from_handle((VkImageView)(uintptr_t)p_image_view);
    const struct radv_image *image = view->image;
    if (!image || image->plane_count != 1 || image->disjoint || !image->bindings[0].bo ||
            view->plane_id != 0 || view->vk.view_type != VK_IMAGE_VIEW_TYPE_2D ||
            view->vk.aspects != VK_IMAGE_ASPECT_COLOR_BIT || view->vk.level_count != 1 ||
            view->vk.layer_count != 1 || image->vk.samples != VK_SAMPLE_COUNT_1_BIT ||
            !(image->vk.usage & VK_IMAGE_USAGE_SAMPLED_BIT)) {
        return false;
    }
    switch (view->vk.format) {
        case VK_FORMAT_R8G8B8A8_UNORM:
        case VK_FORMAT_R8G8B8A8_SRGB:
        case VK_FORMAT_B8G8R8A8_UNORM:
        case VK_FORMAT_B8G8R8A8_SRGB:
            break;
        default:
            return false;
    }
    // The native compositor must not receive unresolved/compressed render data.
    if (radv_image_has_dcc(image) || radv_image_has_cmask(image)) {
        return false;
    }
    memcpy(p_descriptor, view->descriptor.plane0_descriptor, 8 * sizeof(uint32_t));
    return true;
}
