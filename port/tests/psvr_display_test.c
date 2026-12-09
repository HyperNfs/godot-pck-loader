// SPDX-License-Identifier: MIT
// Compile with -D__PS4__ -Itests/mock-psvr-wsi -I<mesa>/src/vulkan/wsi.
#include <assert.h>
#include <stdio.h>
#include "wsi_orbis.c"

static uint64_t now;
static int opens, closes, flips, checkpoints, pending, status_error, stop_calls, stop_failures;
static bool gpu_ok = true;
uint32_t *ac_orbis_raster_slot;
uint64_t orbis_present_wait_ns, orbis_present_waits;
uint64_t os_time_get_nano(void) { return now; }
void orbis_api_count(unsigned id, uint64_t n) { (void)id; (void)n; }
void orbis_api_time(unsigned id, uint64_t n) { (void)id; (void)n; }
bool ac_orbis_wait_gpu_idle(uint64_t timeout) { (void)timeout; return gpu_ok; }
bool ac_orbis_wait_gpu_seq(uint64_t seq, uint64_t timeout) { (void)seq; return ac_orbis_wait_gpu_idle(timeout); }
int sceGnmAreSubmitsAllowed(void) { return 1; }
int sceGnmSubmitDone(void) { ++checkpoints; return 0; }
int sceKernelUsleep(uint32_t us) { now += (uint64_t)us * 1000; return 0; }
size_t sceKernelGetDirectMemorySize(void) { return (size_t)1 << 32; }
int sceKernelAllocateDirectMemory(off_t a, off_t b, size_t n, size_t align, int32_t type, off_t *out)
{ (void)a; (void)b; (void)n; (void)align; (void)type; (void)out; assert(!"unexpected owned allocation"); return -1; }
int sceKernelMapDirectMemory(void **a, size_t n, int32_t p, int32_t f, off_t o, size_t align)
{ (void)a; (void)n; (void)p; (void)f; (void)o; (void)align; return -1; }
int sceKernelReleaseDirectMemory(off_t o, size_t n) { (void)o; (void)n; return 0; }
int32_t sceVideoOutOpen(int32_t u, int32_t b, int32_t i, const void *p)
{ (void)u; (void)b; (void)i; (void)p; return ++opens; }
int32_t sceVideoOutClose(int32_t v) { (void)v; ++closes; return 0; }
void sceVideoOutSetBufferAttribute(void *a, uint32_t f, uint32_t t, uint32_t r, uint32_t w, uint32_t h, uint32_t p)
{ (void)a; (void)f; (void)t; (void)r; (void)w; (void)h; (void)p; }
int32_t sceVideoOutRegisterBuffers(int32_t v, int32_t s, void *const *a, int32_t c, const OrbisVideoOutBufferAttribute *p)
{ (void)v; (void)s; (void)a; (void)c; (void)p; return 0; }
int32_t sceVideoOutSetFlipRate(int32_t v, int32_t r) { (void)v; (void)r; return 0; }
int32_t sceVideoOutGetFlipStatus(int32_t v, OrbisVideoOutFlipStatus *s)
{ (void)v; s->numFlipPending = pending; return status_error; }
int32_t sceVideoOutSubmitFlip(int32_t v, int32_t i, uint32_t m, int64_t a)
{ (void)v; (void)i; (void)m; (void)a; ++flips; return 0; }
static bool stop(void *context)
{
   assert(context == &stop_calls);
   ++stop_calls;
   if (stop_failures) { --stop_failures; return false; }
   return true;
}

int main(void)
{
   int32_t video = -99;
   uint32_t first = 99;
   unsigned char pixels[4][16] = {{0}};
   void *addrs[] = {pixels[0], pixels[1], pixels[2], pixels[3]};
   assert(setenv("ORBIS_SUBMIT_DONE", "1", 1) == 0);
   assert(!godot_psvr_display_available());
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   struct wsi_orbis_scanout *so = wsi_orbis_scanout_create(2, 2, 4, addrs, 2);
   assert(so && godot_psvr_display_available() && opens == 1);
   assert(!godot_psvr_acquire_display(NULL, stop, &video, &first));
   assert(!godot_psvr_acquire_display(&stop_calls, NULL, &video, &first));
   assert(!godot_psvr_acquire_display(&stop_calls, stop, NULL, &first));
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, NULL));
   gpu_ok = false;
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   gpu_ok = true;
   status_error = -1;
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   status_error = 0;
   pending = 1;
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   pending = 0;
   assert(video == -99 && first == 99 && godot_psvr_display_available());
   assert(godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   assert(video == 1 && first == 4 && !godot_psvr_display_available());
   pending = 3;
   assert(wsi_orbis_flips_pending(so) == 0); // Compositor flips must not pin TV swapchain images.
   pending = 0;
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   assert(!wsi_orbis_scanout_create(2, 2, 4, addrs, 2) && opens == 1);
   assert(!godot_psvr_release_display(&first));
   assert(wsi_orbis_scanout_present(so, 0, pixels[0], 8, 0));
   assert(flips == 0 && checkpoints == 1);
   unsigned char different[16] = {0x99};
   so->owns_buffers = true;
   assert(wsi_orbis_scanout_present(so, 0, different, 8, 0));
   assert(pixels[0][0] == 0 && flips == 0); // The fallback path must not copy either.
   so->owns_buffers = false;
   stop_failures = 1;
   assert(!godot_psvr_release_display(&stop_calls));
   assert(!godot_psvr_display_available());
   assert(wsi_orbis_scanout_present(so, 1, pixels[1], 8, 0) && flips == 0);
   assert(godot_psvr_release_display(&stop_calls));
   assert(godot_psvr_display_available());
   assert(wsi_orbis_scanout_present(so, 0, pixels[0], 8, 0) && flips == 1);
   assert(!godot_psvr_release_display(&stop_calls));
   struct wsi_orbis_scanout *other = wsi_orbis_scanout_create(2, 2, 4, addrs, 2);
   assert(other && !godot_psvr_display_available());
   assert(!godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   wsi_orbis_scanout_destroy(other);
   assert(godot_psvr_display_available());
   assert(godot_psvr_acquire_display(&stop_calls, stop, &video, &first));
   stop_failures = 2;
   int calls_before = stop_calls, checkpoints_before = checkpoints;
   wsi_orbis_scanout_destroy(so);
   assert(stop_calls == calls_before + 3 && checkpoints == checkpoints_before + 2);
   assert(closes == 2 && !godot_psvr_display_available());
   assert(!godot_psvr_release_display(&stop_calls));
   puts("PASS: shared VideoOut lease, GPU/flip drain failures, TV suppression/checkpoint, retry and teardown");
}
