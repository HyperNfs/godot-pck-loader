# PS4 renderer findings — source investigation, not validated functionality

The game uses Godot 4.3's mobile renderer. Keep its original assets, shaders,
scene rendering and physics rather than replacing them with the ALVR lobby.

## Candidate 1: PS4-OpenGNM/vulkan-ps4

https://github.com/PS4-OpenGNM/vulkan-ps4

Local checkout: `~/ps4-godot-port-research/vulkan-ps4`.
Revision examined: `f4d940b723771b3fe637e8ac0704bb5d6ab19622`.

The README's existence/claimed Vulkan version is not sufficient evidence for
Godot compatibility. `src/vk_ps4_vulkan11.c` explicitly reports
`multiview = VK_FALSE`. That must be resolved or a correctly implemented
alternative stereo path established; do not just change the reported flag.

## Candidate 2: DolphinPS4's Mesa/RADV port

https://github.com/iHaiDeeZ/DolphinPS4

Local checkout: `~/ps4-godot-port-research/dolphin-ps4`.
Revision examined: `69360a158a9619d7c877d4229c2b37b0a34982dc`.

More promising source lead, but **not** a ready Godot rendering backend:

- `scripts/build-mesa.sh` cross-builds Mesa 26.0.8 RADV using OpenOrbis, the ACO
  shader compiler, no LLVM, no GL, static libraries and no window-system
  platform. Requires additional libc/libc++ overlays and patched Mesa sources.
- `port/mesa/ac_ps4_drm.c` replaces Mesa's AMD kernel interface with PS4 direct
  memory, GPU virtual addresses and GNM command submission. It resolves system
  GNM symbols at runtime; it is not a Linux DRM driver running on the console.
- `patches/dolphin-ps4.patch` states that RADV is statically linked: there is no
  Vulkan loader on PS4. A stock `dlopen("libvulkan.so")` path will not work.
- That patch's `VKSwapChain.cpp` changes explicitly say there is no window system.
  It constructs three linear RGBA8 images, allocates GPU/CPU-coherent visible
  memory, aligns VideoOut buffers to 2 MiB, respects image subresource row pitch,
  and registers those addresses with VideoOut.
- Presentation is a GPU-queued native flip after rendering commands. Its fallback
  waits for a Vulkan fence before a CPU VideoOut flip. Image acquisition also
  waits until the buffer is off-screen, rather than rendering over the image
  currently being scanned out.
- Dolphin uses placeholder surface/swapchain handles **only with its own patched
  functions that bypass standard WSI calls**. Copying those handles into stock
  Godot would be incorrect and potentially crash the driver.
- This TV swapchain is not proof of headset rendering. PSVR display/reprojection
  needs its own integration, using the ALVR hardware reference where appropriate.

No Dolphin/Mesa integration code was copied into the engine overlay. Review the
licenses before reusing implementations; learning API/architecture does not mean
relicensing GPL application code as MIT. In particular the native platform must
not depend on a copyrighted game executable or on a PC streaming runtime.

## Godot 4.3 connection points checked

Paths below are relative to `~/ps4-godot-port-research/godot-4.3`:

- `drivers/vulkan/rendering_context_driver_vulkan.h`: platform subclasses can
  override `_get_platform_surface_extension()`, `_create_vulkan_instance()` and
  `surface_create()`. Surface helpers store actual `VkSurfaceKHR` handles.
- `drivers/vulkan/rendering_context_driver_vulkan.cpp:93` registers
  `VK_KHR_surface` as required. It loads actual surface capability/query entry
  points and uses `vkDestroySurfaceKHR` for destruction.
- `drivers/vulkan/rendering_device_driver_vulkan.cpp:489` registers
  `VK_KHR_swapchain` as required. Queue submission/presentation, image acquire,
  synchronization, swapchain image views/framebuffers and release expect working
  Vulkan WSI functions, not merely an initialized Vulkan device.
- The same device driver queries and enables actual multiview features. A future
  native driver must report capabilities honestly and pass a stereo rendering
  check with the required shaders, image layers and synchronization.

Possible integration routes to evaluate after engine-runtime linking:

1. Implement native VideoOut-backed Vulkan surface/swapchain semantics around
   the static driver, including dispatch and correct fence/semaphore behavior.
   This could preserve more of Godot's standard Vulkan path, but is substantial
   driver implementation, not a few symbol aliases.
2. Add a platform-specific rendering context/device integration that manages
   native presentable images. It must preserve Godot's command-queue ordering and
   acquire/release lifetimes; do not quietly bypass synchronization.

These were the initial integration options, before finding the separate Orbis
Mesa WSI implementation below. The experimental platform now enables Vulkan
through that implementation; this is not a claim of working console rendering.
Native instance/device/shaders, frame contents, synchronization and sustained
hardware output still require verification.

## Candidate 3: orbis-ports/mesa-ps4 — selected experimental backend

https://github.com/orbis-ports/mesa-ps4

Revision: `1a59cc147b54e3970814b37313e2f27357672e9d`, branch `orbis`.
Unlike Dolphin's application-specific bypass, this fork implements native Vulkan
WSI: the standard headless-surface extension creates a surface backed by PS4
VideoOut. The headless extension name does not mean the dummy Godot renderer.
`src/vulkan/wsi/wsi_common_orbis.c` and `wsi_orbis.c` manage real scanout buffers,
registration, image acquisition and native presentation.

- Built the static RADV/ACO driver directly in Termux with the required
  `orbis-compat` overlay and native zlib. No copyrighted game binary or streaming
  PC is involved.
- Its executable dependency link probe passed, producing a 26,665,320-byte PS4
  ELF. This establishes symbol resolution, not a console execution result.
- Added Godot's `DisplayServerPS4` and Vulkan context subclass. It creates an
  actual `VK_EXT_headless_surface` surface, initializes Godot's rendering device
  and screen, and performs failure-path cleanup. The display object cross-build
  passes. The complete graphics-enabled engine now links and converts to a
  SELF; its diagnostic PKG validates and extracts correctly. Actual console
  output and GPU execution are still unverified.
- Godot's Volk now resolves the statically linked ICD entry point directly.
  A host contract test verifies this dispatch and its cleanup/version fallback.
  No Vulkan loader or validation-layer support is being fabricated.
- The fork's authors report native hardware results; those reports have not
  been independently validated with this Godot port.

### PSVR ownership is still unresolved

The existing WSI code owns a private VideoOut handle and its registered scanout
buffers. The working ALVR-derived prototype independently opens VideoOut,
registers VR-format buffers, selects headset output mode and initializes native
reprojection. Those paths cannot simply be enabled together: the firmware can
reject another open handle, and concurrent flips/registration would be unsafe.

A proper XR path must coordinate or hand over the existing output session,
wait for outstanding GPU work, preserve buffer formats/indices and teardown
ordering, and restore ordinary output when XR stops. Stereo render textures are
not automatically usable as PSVR scanout/reprojection buffers. Calibrated lens
geometry, render-time poses, image-layer selection and GPU/CPU synchronization
must be handled explicitly. No such bridge has been implemented or tested yet.
