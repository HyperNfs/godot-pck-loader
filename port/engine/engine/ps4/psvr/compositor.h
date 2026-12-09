// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>
struct ReprojPose;

// 1.2x supersampling; native PSVR1/TV scanout remains 1920x1080.
// shortcut: synchronous CPU readback limits throughput; use synchronized GPU sharing if frame time regresses.
constexpr uint32_t PSVR_EYE_WIDTH = 1152;
constexpr uint32_t PSVR_EYE_HEIGHT = 1296;

// Render-thread/single-owner API. An explicit VideoOut module enables reversible
// mode switching on Mesa's initially-default handle; otherwise require an existing VR mode.
// Stop even after failed startup. A failed stop retains outstanding ownership for retry.
bool psvr_compositor_start(int hmd_module, int videoout_module = -1);
bool psvr_compositor_stop();
bool psvr_compositor_active();
// Copies two tightly packed 8-bit eyes into a retired native slot. Both null means black.
// Busy slots drop the update without modification. The SDK keeps reprojection running.
bool psvr_compositor_submit(const uint8_t *left, const uint8_t *right, size_t bytes, bool bgra,
                            const float uv[2][4], const ReprojPose *pose);
