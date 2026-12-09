// Minimal decision-test fixture; real RADV ABI is separately cross-compiled.
#ifndef MOCK_RADV_IMAGE_VIEW_H
#define MOCK_RADV_IMAGE_VIEW_H
#include <stdbool.h>
#include <stdint.h>
#include <vulkan/vulkan.h>
struct radv_image {
    struct { VkSampleCountFlagBits samples; VkImageUsageFlags usage; } vk;
    unsigned plane_count;
    bool disjoint, has_dcc, has_cmask;
    struct { void *bo; } bindings[3];
};
struct radv_image_view {
    struct {
        VkImageViewType view_type;
        VkFormat format;
        VkImageAspectFlags aspects;
        uint32_t level_count, layer_count;
    } vk;
    struct radv_image *image;
    unsigned plane_id;
    union { uint32_t plane0_descriptor[8]; } descriptor;
};
static inline struct radv_image_view *radv_image_view_from_handle(VkImageView view) {
    return (struct radv_image_view *)(uintptr_t)view;
}
static inline bool radv_image_has_dcc(const struct radv_image *image) { return image->has_dcc; }
static inline bool radv_image_has_cmask(const struct radv_image *image) { return image->has_cmask; }
#endif
