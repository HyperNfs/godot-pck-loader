#include "../engine/ps4/psvr_image_descriptor.h"
#include "radv_image_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    struct radv_image image = {0};
    image.vk.samples = VK_SAMPLE_COUNT_1_BIT;
    image.vk.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
    image.plane_count = 1;
    image.bindings[0].bo = &image;
    struct radv_image_view view = {0};
    view.image = &image;
    view.vk.view_type = VK_IMAGE_VIEW_TYPE_2D;
    view.vk.aspects = VK_IMAGE_ASPECT_COLOR_BIT;
    view.vk.level_count = view.vk.layer_count = 1;
    for (unsigned i = 0; i < 8; ++i) view.descriptor.plane0_descriptor[i] = 0xabcd0000 + i;
    uint32_t output[8], saved[8];
    memset(output, 0x55, sizeof(output));
    memcpy(saved, output, sizeof(output));
    assert(!godot_psvr_copy_texture_descriptor(0, output));
    assert(!godot_psvr_copy_texture_descriptor((uintptr_t)&view, NULL));
    assert(!memcmp(output, saved, sizeof(output)));
    const VkFormat formats[] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB,
        VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_B8G8R8A8_SRGB};
    for (unsigned i = 0; i < 4; ++i) {
        view.vk.format = formats[i];
        assert(godot_psvr_copy_texture_descriptor((uintptr_t)&view, output));
        assert(!memcmp(output, view.descriptor.plane0_descriptor, sizeof(output)));
    }
#define REJECT(change, restore) do { \
    memcpy(output, saved, sizeof(output)); \
    change; \
    assert(!godot_psvr_copy_texture_descriptor((uintptr_t)&view, output)); \
    assert(!memcmp(output, saved, sizeof(output))); \
    restore; \
} while (0)
    REJECT(view.image = NULL, view.image = &image);
    REJECT(image.bindings[0].bo = NULL, image.bindings[0].bo = &image);
    REJECT(image.plane_count = 2, image.plane_count = 1);
    REJECT(image.disjoint = true, image.disjoint = false);
    REJECT(view.plane_id = 1, view.plane_id = 0);
    REJECT(view.vk.view_type = VK_IMAGE_VIEW_TYPE_2D_ARRAY, view.vk.view_type = VK_IMAGE_VIEW_TYPE_2D);
    REJECT(view.vk.aspects = VK_IMAGE_ASPECT_DEPTH_BIT, view.vk.aspects = VK_IMAGE_ASPECT_COLOR_BIT);
    REJECT(view.vk.level_count = 2, view.vk.level_count = 1);
    REJECT(view.vk.layer_count = 2, view.vk.layer_count = 1);
    REJECT(image.vk.samples = VK_SAMPLE_COUNT_4_BIT, image.vk.samples = VK_SAMPLE_COUNT_1_BIT);
    REJECT(image.vk.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, image.vk.usage = VK_IMAGE_USAGE_SAMPLED_BIT);
    REJECT(view.vk.format = VK_FORMAT_R16G16B16A16_SFLOAT, view.vk.format = VK_FORMAT_B8G8R8A8_SRGB);
    REJECT(image.has_dcc = true, image.has_dcc = false);
    REJECT(image.has_cmask = true, image.has_cmask = false);
    puts("PASS: PSVR sampled descriptor copy, formats, rejection and unchanged failure output");
    return 0;
}
