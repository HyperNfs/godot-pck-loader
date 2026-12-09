# 4 · Stereoscopic rendering and reprojection

1152×1296 per eye, one BGRA atlas, per-eye tangents computed from the device field of view, and the HMD reprojection compositor that owns scanout. Includes the frame checkpoint that keeps the PS menu from crashing.

### 4.1 Eye size and buffers

`port/engine/ps4/psvr/compositor.h`:

```cpp
constexpr int PSVR_EYE_WIDTH  = 1152;   // 1.2x the panel's 960
constexpr int PSVR_EYE_HEIGHT = 1296;   // 1.2x 1080
```

The headset panel is 1920×1080 (960×1080 per eye); rendering at 1152×1296 per eye is the
supersample the shipped build uses. `get_render_target_size()` returns exactly this, so the
XR viewport has `array_layers = 2`, one layer per eye. Do not change it without changing
`compositor.cpp`'s `EYE_SIZE`/`TOTAL_SIZE` math and the readback assumption.

### 4.2 Projection and view transforms (per eye)

```cpp
Projection PSVRInterface::get_projection_for_view(uint32_t view, double, double near, double far) {
    const HmdFieldOfView &f = hmd.fov;
    projection.set_frustum(-(view == 0 ? f.tan_out : f.tan_in) * near,
                            (view == 0 ? f.tan_in : f.tan_out) * near,
                           -f.tan_bottom * near, f.tan_top * near, near, far);
}
Transform3D PSVRInterface::get_camera_transform() { return scaled_pose(head_transform); }
Transform3D PSVRInterface::get_transform_for_view(uint32_t view, const Transform3D &camera) {
    return camera * scaled_pose(eye_transform[view]);
}
```

So: Godot renders two views from the two calibrated eye transforms, with asymmetric
frusta from the headset's own tangents. Nothing is guessed; no IPD constant appears in our
code — the SDK supplies it through the eye poses.

### 4.3 From the XR viewport to the headset

`post_draw_viewport()` (`xr_interface_psvr.cpp:293`) is where the pixels leave Godot:

1. Reject unless the target is 1152×1296, 2 layers, 1 mip, 1 sample, RGBA8/BGRA8, and
   `CAN_COPY_FROM`. Anything else (HDR, MSAA) is a hard error → VR shuts down, TV remains.
2. `stereo_readback.read(rd, color, format, batched)` copies **both** layers in one GPU
   atlas pass, then one CPU read (`stereo_readback.h`; per-eye fallback if the driver
   refuses an array copy).
3. `psvr_compositor_submit(left, right, bytes, bgra, uv, &render_pose)`.
4. Return `{}` — the native compositor owns scanout; Godot does **not** blit to the TV.

UV rect per eye comes from the same tangents:

```cpp
uv[eye][0] = 1.0f / (f.tan_out + f.tan_in);
uv[eye][1] = 1.0f / (f.tan_top + f.tan_bottom);
uv[eye][2] = (eye == 0 ? f.tan_out : f.tan_in) * uv[eye][0];
uv[eye][3] = f.tan_top * uv[eye][1];
```

and is passed to the native compositor, which samples the eye texture with it — that is how
the supersampled image is warped into the lens-corrected panel image.

### 4.4 Native compositor + reprojection

`psvr_compositor_submit()` (`port/engine/ps4/psvr/compositor.cpp`) does:

- Two 16 MiB (`BUFFER_SIZE 0x1000000`) scanout buffers + two eye buffers in one direct-memory
  block (`ALIGNMENT 0x200000`, prot `0x33`), plus 64-bit retire labels at `LABEL_OFFSET`.
- Convert RGBA→BGRA when the readback is RGBA (vectorised, in-place).
- Build an AMD `GnmTexture` (T#) with `gnm_texture_linear_bgra()`: data format 10
  (`8_8_8_8`), num format 9 (sRGB), swizzle BGRA, tiling `DisplayLinearAligned` (8),
  type `Color2D` (9); a sampler S# with clamp/bilinear/lod 0.
- Submit via `sceHmdReprojectionStart(...)` with `reproj_submit_stereo(..., &render_pose)`
  and `time_us = 3000`; the SDK does late rotational reprojection to the display time.
- Only submit into a slot whose label is `0` (retired). Set the label, full seq-cst fence
  (write-combined memory), submit. A busy slot means **drop this frame**, never overwrite.
- `sceHmdReprojectionSetDisplayBuffers(videoout, first, first + 1, nullptr)` is called once
  with the Mesa-provided buffer group.

`ReprojPose` must carry the **timestamp of the tracker sample that produced the rendered
pose**:

```cpp
struct ReprojPose { float position[3]; float orientation[4]; uint32_t pad0;
                    uint64_t timestamp; uint64_t unk28; uint32_t unk30; uint32_t pad1; };
```

`post_draw_viewport()` returns early while `render_pose.timestamp == 0`, i.e. before the
first valid pose — no fabricated first frame.

### 4.5 Scanout mode and the TV hand-off

- Output mode is switched with `sceVideoOutConfigureOutputMode_` (resolved with `dlsym`,
  trailing underscore is part of the name): `refresh_rate = 13` (119.88 Hz),
  `resolution = 0xFFFFFFFFC1FFFFFF`. Already-VR (`13` or `35`) is accepted and left alone.
- Two buffers registered with `sceVideoOutRegisterBuffers(video, first, buffers, 2, &attr)`,
  `attr = {format 0x80000000 (A8R8G8B8 sRGB), tmode 0 (tiled), width = pixelPitch = 1920,
  height = 1080, reserved[0] = 7}`.
- `park_output()` blanks and waits for `numFlipPending == 0 && numGpuFlipPending == 0 &&
  currentBuffer == -1` before releasing the display.
- The display is **leased from Mesa**, not opened twice:
  `godot_psvr_acquire_display(context, stop_cb, &video, &first)` in
  `port/engine/mesa/psvr_display.h`; it drains flips, suppresses TV presents, and calls
  back into the engine to stop reprojection and restore TV mode. `first > 14` is rejected
  (buffer group index sanity).
- `end_frame()` calls `sceGnmSubmitDone()` on every rendered frame. Without it, PS-menu
  **suspend/close hangs or crashes** — this was a real bug, not a nicety.
- `display_server_ps4.cpp` uses `VK_EXT_headless_surface` (`vkCreateHeadlessSurfaceEXT`)
  and sets `ORBIS_SUBMIT_DONE=1`, because there is no real window system.

### 4.6 What the game must satisfy

Godot only reaches this path when the XR viewport exists, so the project must have
`xr/shaders/enabled = true`, `openxr/enabled = true` (XRServer is initialised) and Vulkan
Forward+/Mobile. Single-threaded rendering is mandatory: the interface refuses
`RENDER_SEPARATE_THREAD` because the readback and the reprojection submit run on the render
thread.

---

---

Next: [PCK loader](05-pck-loader.md)
