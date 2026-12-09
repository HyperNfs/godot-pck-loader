// SPDX-License-Identifier: MIT
// Included by wsi_orbis.c; scanout registration and all calls are render-thread confined.
#include "psvr_display.h"

bool godot_psvr_display_available(void)
{
   return godot_psvr_outputs && !godot_psvr_outputs->next && !godot_psvr_outputs->vr_stop;
}

bool godot_psvr_acquire_display(void *context, bool (*stop)(void *), int32_t *video, uint32_t *first_index)
{
   if (!context || !stop || !video || !first_index || !godot_psvr_display_available())
      return false;
   struct wsi_orbis_scanout *so = godot_psvr_outputs;
   extern bool ac_orbis_wait_gpu_idle(uint64_t timeout_ns);
   if (!ac_orbis_wait_gpu_idle(WSI_ORBIS_THROTTLE_NS))
      return false;
   const uint64_t deadline = os_time_get_nano() + WSI_ORBIS_THROTTLE_NS;
   for (;;) {
      OrbisVideoOutFlipStatus status;
      memset(&status, 0, sizeof(status));
      if (sceVideoOutGetFlipStatus(so->video, &status) != 0)
         return false;
      if (status.numFlipPending == 0)
         break;
      if (os_time_get_nano() >= deadline)
         return false;
      sceKernelUsleep(500);
   }
   so->vr_context = context;
   so->vr_stop = stop;
   *video = so->video;
   *first_index = so->count;
   mesa_logi("wsi/orbis: PSVR acquired shared VideoOut %d; output indices %u,%u", so->video, so->count, so->count + 1);
   return true;
}

bool godot_psvr_release_display(void *context)
{
   if (!context)
      return false;
   for (struct wsi_orbis_scanout *so = godot_psvr_outputs; so; so = so->next) {
      if (!so->vr_stop || so->vr_context != context)
         continue;
      if (!so->vr_stop(context))
         return false;
      so->vr_stop = NULL;
      so->vr_context = NULL;
      mesa_logi("wsi/orbis: PSVR returned shared VideoOut %d", so->video);
      return true;
   }
   return false;
}
