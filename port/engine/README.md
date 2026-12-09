# Godot 4.3 / OpenOrbis platform bring-up

## Current workspace after project separation

Canonical platform: `GodotPCKLoader/port/engine/ps4`. The user confirmed 00.16
headset/6DoF/Move tracking and the hand-position hotfix work. Loader builds use
`ps4_app=loader` (default); the original game next door uses `ps4_app=opensaber`.
See `../../README.md` and `../../../OpenSaberPS4/port/README.md` for current paths
and standalone packaging. Preserved loader releases are under `../../builds/`.
The milestone notes below retain their original test status at that time.

### Shared engine update used by OpenSaberPlus 01.19

PS4 pic1 is an OS-managed splash, separate from Godot's boot image and canvas.
The old OS loop never called sceSystemServiceHideSplashScreen; new shell artwork
exposed a retained splash while game/FPS/native VR continued. Match the SDK
Piglet sample: after the first non-exiting Main::iteration, load internal
SystemService and call HideSplashScreen once, log its result; do not retry every
frame or hide on a nonexistent loop/early exit. SystemService is already linked.
Native build passed; test_ps4_splash.py compiles the actual loop and exercises
ordering/one-shot/error/exit cases under UBSan. Real HMD acceptance is pending.
The Plus project also removes all splash visuals, retains its nonvisual loading
sequence and user icon, and generates opaque-black shell pic1 to clear old art.
No change to eye resolution, tracking, reprojection or account profile contracts.

### Shared engine update used by OpenSaberPlus 01.15

01.14 was user-confirmed playable at 50–60 FPS. 01.15 adds 1152x1296 per-eye
inputs (1.2x supersampling) with unchanged 1920x1080 native output, stereo atlas
and format conversion. Bounded compositor owned memory grows from 48 to 56 MiB;
new dimensions/allocation/label bounds pass strict host tests. Higher-resolution
PS4 performance remains unmeasured. Native startup exposes a validated initial
launch-user ID to standalone game profiles, failing before scripts if identity
is unavailable. No account display names are used. The last fully valid set of
head/eye/render transforms is retained on tracking loss while tracking validity
is still false; no initial pose or restored tracking is fabricated. Real SDK
occlusion/recovery and two-account launches need console acceptance.

### Shared engine update used by OpenSaberPlus 01.14

The replacement game is staged separately in `../../../OpenSaberPlusPS4` from
arpruss/OpenSaberPlus revision `8c5295cdaadf02ea7418b0c6cbea20240ba913af`.
It remains compatible with our Godot 4.3 backend; no 4.6 engine port was needed
for host boot/logic tests. Original 01.12 and the first Plus 01.13 are preserved.

`psvr/stereo_readback.h` batches both 960x1080 layers into one reusable GPU atlas
and performs one fenced `texture_get_data`, instead of two. It deliberately does
NOT use CPU_READ, which bypasses queued-GPU-copy synchronization in Godot. On a
creation/copy/read failure it drains via the old per-eye readback, frees the atlas
and caches fallback until next initialization; owned native stereo-slot retirement
and BGRA conversion are unchanged. About 8 MiB extra GPU memory and two GPU copies
are traded for one fewer full readback stall; net speedup needs hardware timing.
Local capped native logs report readback/native-copy averages after 120 frames
and then every 1200; those numbers are not HMD FPS. No common Godot/Mesa change.

Native compile/link and the complete strict UBSan backend suite pass, including
the actual-helper byte-order/lifetime/fallback tests documented in `../tests/PSVR.md`.
Exported-PCK boot/controls/map/profile and MSDF/HUD tests pass too. These checks
are NOT PS4 GPU transfers, headset colour/quality, complete songs or FPS acceptance.
No automatic installation/launch is performed by the standalone packager.

### Shared engine update used by Open Saber 01.12

User confirmed native BeatSaver downloads work in 01.10, validating the DNS pool
repair. Its descriptor-only channel-selection optimization regressed colours.
01.12 restores the proven SDK BGRA descriptor and converts RGBA in four-pixel
vectors (vpshufb in native x86_64 output). Strict UBSan tests compare every pixel
of both eye buffers against scalar conversion, plus unchanged BGRA copies, alpha,
slot retirement, busy-slot rejection and retryable cleanup. Resolution, readbacks,
fences and tracking remain unchanged. HMD colours/FPS need console confirmation.
The original game's bounded v4 adapter and Options tap/hold distinction live next
door. Loader binaries are not rebuilt; original diagnostics retain their BGRA API.

### Historical shared engine update used by Open Saber 01.10

Fresh console logs showed native DNS failed in 01.09 (HTTP result 3 / status 0).
The helper now owns a real 16 KiB sceNet pool per lookup rather than passing pool
ID 0; it destroys the resolver before the pool on success/failure and reports the
native error code. Strict-warning UBSan tests require a live nonzero pool and
check pool/resolver creation failures, lookup failure, cleanup ordering and bytes.
Native DNS/TLS success still needs console testing; HTTPS verification is unchanged.

The stereo compositor copies native RGBA/BGRA bytes unchanged and selects channels
in the GPU descriptor, avoiding the CPU pixel-swizzle loop. Existing BGRA callers
retain their compatible wrapper. Actual descriptor tests verify only RGB selectors
change; compositor ownership, slot retirement, black frames and fences remain.
Eyes stay 960x1080 and synchronous Vulkan readbacks remain; no measured FPS claim.
Open Saber keeps the synchronous map-worker and every-iteration IMU fixes. Loader
binaries are NOT rebuilt. Matching 01.10 symbols/source/tests are preserved beside
the package; no automatic console install or launch.

### Historical shared engine update used by Open Saber 01.08 / 01.09

Open Saber 01.06 boots/renders, but the user reports below-floor head height,
lower-rate sabers and a custom-map Play crash. 01.08 includes the unpublished
01.07 IMU fix: every native tracker iteration updates all device motion sensors
before any camera-success/duplicate/failure early continue. Camera rate and
headset late reprojection are unchanged; this is not measured 120 Hz tracking.
The game handles floor-height recenter and synchronous PS4 chart parsing.

IPPS4 now overrides hostname lookup with sceNetResolver; Unix getaddrinfo expects
resolv.conf absent from the sandbox. Resolver handles are per-lookup, bounded and
destroyed on success/error. IPv4 is returned in network-byte order; explicit IPv6
queries remain unsupported. Native compile/link and strict UBSan mocked resolver,
Move and camera/tracker tests pass. Live PS4 DNS/HTTPS and controller smoothness
still require console testing. Installed/preserved GDOT00001 remains untouched.

Resolver host self-check (from port):

```sh
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -Itests/mock-ip-ps4 tests/ps4_resolver_test.cpp -o "$HOME/ps4-resolver-test"
"$HOME/ps4-resolver-test"
```

### Historical shared engine update used by Open Saber 01.06

The user confirmed Open Saber 01.05 renders/runs; 01.06 is a new unverified
candidate. It raises eye inputs from 512x512 to the PSVR1 panel's 960x1080 per eye
while retaining calibrated FoV/IPD and the bounded two-slot CPU-readback path.
That is ~4x the pixels and can cost FPS; this is not a zero-copy optimization.

Moves now publish native trigger/button input through XRControllerTracker, clearing
stale/disconnected reports. Existing ALVR-derived SDK controller prediction is
set to 8.333 ms with a 16.667 ms cap. Headset late reprojection stays unchanged;
there is no stream-latency lead, synthetic occlusion/arm tracking, raw HID, battery,
manual LED or haptic integration. Button values come from ALVR's pinned native
Move SDK mapping, not guessed USB report bits. See the game port README for
hold-to-recenter and bindings. GDOT00001's installed/preserved loader is unchanged.

### Historical shared engine update used by Open Saber 01.03

01.02's directory patch incorrectly used undefined __PS4__ and was compiled OUT.
01.03 uses PS4_ENABLED, the actual core build define. Its compiled directory
object has no getcwd/chdir imports (checked by llvm-nm and enforced by the game
packager), replacing unsupported process cwd with per-instance absolute paths.
On a fresh matching Godot checkout, apply
`patches/godot-4.3-ps4-logical-directories.patch` as well as the static-Volk patch,
and keep this platform's `dir_access_ps4.h` available through `platform/ps4`.
Host directory validation test:

```sh
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  ../tests/dir_access_ps4_test.cpp -o "$HOME/ps4-dir-test"
"$HOME/ps4-dir-test"
```

Existing orbis-compat lstat aliases stat: the root check is lexical on PS4, not a
canonical symlink security sandbox. The host symlink test does not prove native
canonicalization. Installed/preserved GDOT00001 00.16 was NOT rebuilt/replaced;
this update was linked into the standalone OSAB00001 candidate only. Its native
startup/suspend fix still requires console testing.

**Experimental source port, not a finished game. Check each release's console status.**

The original game remains a Godot project. This platform supplies console
services and a native Vulkan/VideoOut display; it does not replace GDScript,
physics, the original scenes or the game's Vorbis/chart handling. The display adapter
and the complete graphics-enabled engine now compile and link. OpenOrbis SELF
conversion and diagnostic PKG validation/extraction also pass. Vulkan graphics,
physics, DS4 input and external Squash gameplay have been confirmed on PS4.
00.11 fixed the graphics suspend-checkpoint close crash. The user subsequently
confirmed 00.12's fallback demo survives PS menu/return and closes without bugs or
crashes; YOMI still falls back rather than running its incompatible Godot 3 PCK.
See ../RESUME.md for current paths. 00.16 headset AND Move tracking are now
user-confirmed on console. The hand-position PCK fixes only mesh placement;
engine 00.16 and native tracking remain unchanged.

## 00.16 — tracking-only PS Move candidate

The user subsequently confirmed 00.16 head and Move tracking work. Preserve the
release; reconnect/close/latency checks are still pending. Hand-block placement is
corrected separately in the hand-position PCK; no engine update needed. 00.16 adapts only ALVR-PS4's MIT
`client/src/move.cpp`/`.h` tracking path at commit
`3889e303b9365422397c6570f0fde27aabf4b25f`; existing LICENSE.txt remains intact.
No streaming/network/audio, raw HID/battery, haptics or manual LEDs are integrated.
Unused raw-HID compilation was removed; no button mapping or prediction added.

The optional libSceMove service (0x008f) opens the playing user's two SDK slots,
registers only connected Moves with the existing camera/IMU tracker, retries late
connections, and publishes measured `default` poses as XRPositionalTrackers.
Slot 0/1 maps to left_hand/right_hand, not inferred physical handedness. Native
pose validation, advancing-sample freshness, quality and disconnect gating hide
invalid/lost controllers. Missing Move support does not disable headset VR.
The demo includes red/blue XRController3D orientation markers, not sabers/grips.

Imported unregister now returns success/failure: failed unregister retains the
registration/handle, blocks eviction and prevents close/term/free until retried.
Move close/term and session cleanup are retryable. Controller and scene tests
cover discovery, reconnect, sample/pose validity, slot limits, priority, teardown
failures, XR node transforms and tracking-driven visibility. Native compile/link
passes. See ../../builds/00.16/ and ../vr-demo/README.md; hardware retest needed.

## Historical 00.15 startup/VR-metadata correction — headset/6DoF confirmed

00.14 console logs confirm engine/demo load and native PSVR initialization failure;
not an established engine-launch crash. The native diagnostic file was absent
because `log_init` had no caller. Its SFO also incorrectly set ATTRIBUTE=0.
Godot's screen_create only creates a wrapper: the actual swapchain/display handle
appears on the first draw, after the scene's previous immediate `_ready` startup.

00.15 fixes these omissions: native logging before SDK calls, module/user return
codes, a preflight display-availability check, scene startup after first draw
(cancellable on stop/exit), and ATTRIBUTE=0x04004000 matching the native prototype
(PSVR supported + required). **The shell now requires a connected PSVR to launch.**
A failed-stage SDK code still needs a new console log; do not claim the exact
previous SDK failure was diagnosed from the generic 00.14 message alone.
Prior releases stay preserved. See `../../builds/00.15/` for the new candidate.

## Historical 00.14 native PSVR candidate — startup failed on console

`../../builds/00.14/` contains the engine installer and separate stereo-demo
PCK. The engine now registers a real **PSVR** XR interface; ordinary projects do
not activate it. `../vr-demo/` initializes it and renders three stationary markers
through calibrated eye projections and actual camera/IMU eye poses. There is no
MobileVR, guessed IPD/FoV, locomotion or replacement-game implementation.

The interface loads native services, borrows Mesa's single VideoOut, requests
119.88 Hz VR output and restores the handle's known initial Any/default request,
verifying the prior resolution/rate before returning TV ownership. This is not a
new guessed current-output-mode getter ABI. The lease requires Mesa's fresh,
otherwise unconfigured handle; custom output-mode callers would need a new contract.

Bring-up uses synchronous Vulkan readback of two 512x512 RGBA8/BGRA8 eye layers,
then copies into two alternating native input pairs. Firmware 11.00 analysis
established that the SDK clears obsolete input labels after its compute wait.
Busy slots are dropped, never overwritten; write-combined stores are fenced
before enqueue. Stop/finalize, confirmed blank scanout and drained flips precede
memory release. Failed teardown retains ownership and retries before engine/device
cleanup; modules remain resident. Do not replace native completion with Mesa's
wait helper, which does not observe the HMD service's private compute counter.

Initial tracking requires advancing SDK samples, valid eye poses and positional/
orientation quality; stale/lost tracking blacks out the demo. Clock freshness does
not assume the SDK shares the application's epoch. SubmitDone remains in native
frame end for PS-menu/close even when no TV mirror blit occurs.

Native compile/link, SELF/layout/PKG validation and extracted-payload comparisons
pass, as do strict-warning UBSan backend/failure tests and host tests of both actual
exported PCKs. Host XR fixtures skip rendering: **none proves headset pixels,
mode restoration, comfort, or PS-menu close under the new active service path**.
Use the package/readme and delivery status in the release folder; 00.11–00.13
artifacts are preserved. The original Open Saber/Move integration is still pending.

### Historical 00.13

00.13's compositor-owner source was compiled but linker-stripped without XR
callers. Its fallback/input/menu/close tests passed on the user's console; it did
not activate native VR. The later scene-only milestone used a host XR fixture.
Those claims do not establish acceptance of the new 00.14 native path.

### Historical 00.12 integration

00.12 was a PCK loader / backend-integration build, **not a VR or Open Saber release**.
It preserves 00.11's per-frame and exit-loop SubmitDone policy. All eight imported
PSVR hardware translation units now participate in the graphics engine build;
SCons compiles the pinned RADV descriptor bridge with the actual Mesa flags and
tracks its source/header/driver dependencies. Unused backend functions are still
linker-stripped until runtime XR callers exist; no HMD/camera/Move service is opened.

`mesa/psvr_display.h` exposes the render-thread-only shared VideoOut lease. It
drains GPU/pending flips, refuses a second owner, suppresses TV copies/flips
while leased (but keeps the frame checkpoint), and requires successful compositor
cleanup before returning ownership. Destroy retries failed cleanup without freeing
buffers; permanent failure intentionally parks teardown until shell termination.
This is an ownership seam, **not stereo-image synchronization**. No production
caller acquired it automatically in 00.13; 00.14 adds the opt-in XR caller above.

## Historical 00.13 compositor owner (not activated in that release)

`ps4/psvr/compositor.cpp` now connects the lease to native reprojection setup.
It registers two separate tiled VR output buffers, tracks the returned buffer
group separately from indices, and rolls back startup in retryable stages.
Before freeing output memory it stops reprojection, drains ordinary and GPU flip
queues, and confirms a blank scanout; an empty flip queue alone is insufficient.
The 00.13 version never opened/closed VideoOut or changed its flip rate/HDMI mode.

The render-thread caller must keep libSceHmd loaded until stop succeeds. In 00.13,
startup required an already confirmed 1920x1080 89.91/119.88 Hz output: ordinary TV
modes are rejected unchanged. Safe output-mode save/switch/restore needs a verified
ABI; no activation caller, eye-image synchronization or XR interface existed in
that release. The 00.14 implementation above supersedes those source limitations. The existing 00.12
package/source/symbol archives are unchanged. 00.13 retains a new source snapshot
and matching engine symbols. Native engine compile/link and
strict-warning UBSan/mock tests pass; test commands are in `../tests/PSVR.md`.

## Sources and toolchain

Local engine: `~/ps4-godot-port-research/godot-4.3`, Godot revision
`77dcf97d82cbfe4e4615475fa52ca03da645dbd8` (4.3 stable).
Its `platform/ps4` is a symlink to this directory's canonical `ps4` source.
Never overwrite another platform implementation to create that link.

Build tools run natively in Termux: Clang/LLD 21, SCons and LLVM tools.
The SDK is OpenOrbis v0.5.4 at `~/ps4-tools/OpenOrbis/PS4Toolchain`;
`OO_PS4_TOOLCHAIN` or SCons `openorbis=...` can select another installation.
Debian/proot is only used for the official ARM64 Linux Godot host tests, not for
the PS4 cross-build.

The native graphics dependencies are pinned, not interchangeable with stock
Linux Mesa or the unrelated `PS4-OpenGNM/vulkan-ps4` implementation:

| Repository | Revision | Local directory under `~/ps4-godot-port-research` |
| --- | --- | --- |
| https://github.com/orbis-ports/mesa-ps4 | `1a59cc147b54e3970814b37313e2f27357672e9d` | `mesa-ps4` |
| https://github.com/orbis-ports/orbis-compat | `6922a7b6f4291a28edd239f1a4db50ed7aa00359` | `orbis-compat` |
| https://github.com/orbis-ports/orbis-porting-kit | `213b0c38ff25ea7ca402c8844a6494086d0f1cae` | `orbis-porting-kit` |

The built compatibility overlay fixes the legacy SDK's undersized pthread
attributes and incompatible wchar/stat/clock interfaces. Its headers must
precede SDK headers; `detect.py` enforces that order. Do not omit it merely
because a translation unit happens to compile against the SDK alone.

## Build preparation

For a fresh checkout, apply these patches to the corresponding pinned sources:

- `patches/godot-4.3-static-volk.patch`: initialize Volk from the statically
  linked ICD, not `dlopen("libvulkan.so")`.
- `patches/orbis-compat-termux-host.patch`: use Bionic's malloc declaration in
  Android host checks, without changing the PS4-target declaration.

Build `orbis-compat` with its `build.sh` and the selected SDK. Then create the
Godot-specific archive, keeping the original archive intact:

```sh
cd ~/ps4-godot-port-research/orbis-compat
cp build/liborbis-compat.a build/liborbis-compat-godot.a
llvm-ar d build/liborbis-compat-godot.a orbis_thread_atexit.o
```

The removed member supplies a fallback TLS destructor hook. This platform links
its own tested implementation with error handling, reentrant registration and
normal main-thread shutdown; linking both strong definitions would fail.
The five corrected `build/libc16/*.o` objects are also linked by the platform.

Mesa was configured with native Termux Meson/Ninja/Mako and a generated cross
file at `~/ps4-godot-port-research/mesa-cross-termux/orbis.ini`. It selects
OpenOrbis, static RADV/ACO, native Orbis WSI and no GL/LLVM. Its source tree
contains build-support instructions. These existing build targets are required:

```sh
ninja -C ~/ps4-godot-port-research/mesa-ps4/build-orbis -j3 \
  src/amd/vulkan/libvulkan_radeon.a subprojects/zlib-1.3.1/libz.a
```

For 00.12, apply the Godot shared-display patch and copy its two small includes
before building Mesa (the patch targets the pinned revision above):

```sh
cd ~/ps4-godot-port-research/mesa-ps4
git apply /path/to/GodotPCKLoader/port/engine/patches/mesa-psvr-shared-display.patch
cp /path/to/GodotPCKLoader/port/engine/mesa/psvr_display.h src/vulkan/wsi/
cp /path/to/GodotPCKLoader/port/engine/mesa/psvr_display.inc src/vulkan/wsi/
ninja -C build-orbis -j2 src/amd/vulkan/libvulkan_radeon.a
```

The original Open Saber also needs `patches/mesa-orbis-command-staging.patch`
on the pinned Mesa checkout. It raises the former 2 MiB staging limit to a
256-byte-aligned size below gfx7's 20-bit IB limit, preserves the following
16 KiB-aligned arena window, and does not call an idle GPU hung after a rejected
submission. It retains bounds checks and completion fences. One flat IB still
bounds each submission; larger workloads need splitting, not a wrapped size.
Test the actual parser and limits on the host with:

```sh
python /path/to/GodotPCKLoader/port/tests/test_orbis_command_staging.py
```

Do not reapply an already-applied patch. Keep the includes in sync with the
canonical overlay; do not edit only the copies inside the dependency checkout.

That archive already embeds its common/ACO objects. Do not link a duplicate set
of internal Mesa archives. The driver and compatibility archive are linked
whole; zlib and SDK libraries resolve their remaining dependencies.

## Engine build

```sh
cd ~/ps4-godot-port-research/godot-4.3
scons platform=ps4 target=template_debug debug_symbols=no optimize=size lto=none -j3
```

Defaults select Vulkan and the static Volk loader. OpenGL, editor builds,
non-x86_64 architectures, missing dependencies and unvalidated LTO are rejected.
`vulkan=no` is available for diagnostic headless builds, not as a game renderer.
SCons options `orbis_compat=...` and `mesa_ps4=...` override dependency locations.

`ps4/link.x` collects priority-sorted constructors and TLS subsections. Together
with `--no-rosegment`, this avoids unaligned load segments unsupported by the
console loader. It also preserves the ordinary `.symtab` despite
`debug_symbols=no`: FSELF conversion requires it. Optional weak TLS/trace hooks
with no provider in the pinned runtime are bound to null using
`PROVIDE_HIDDEN`; real definitions still take precedence. No fake SDK functions
are supplied, and missing strong imports remain errors.

```sh
python ~/godot-pck-loader/port/tests/check_ps4_elf.py \
  bin/godot.ps4.template_debug.x86_64.elf
```

The current validated ELF is 92,101,528 bytes, with three 16-KiB-aligned load segments
and a native TLS segment. Its converted `eboot.bin` is about 76 MiB. The resource
pack must be installed as `/app0/eboot.pck` beside `/app0/eboot.bin`; the engine
finds it by executable basename. 00.05 has now run this engine on console and
passed native GPU draw/readback; 00.07's shutdown change needs console testing.

## Implemented boundaries

- `os_ps4.*`: existing POSIX services plus native initialization, entropy,
  microsecond sleeping, main loop and networking. Writable `user://` maps to
  `/data/opensaber/godot`; executable path is `/app0/eboot.bin`.
- `display_server_ps4.*`: actual Vulkan context, surface, device and swapchain.
  Reuses headless desktop-service stubs only; its GPU surface is real native
  VideoOut. Validation layers are unavailable in the static-ICD arrangement.
- `godot_ps4.cpp`: engine startup/run/cleanup and append-only
  `/data/opensaber/godot/boot.log`. Diagnostic directory mode 0755 allows FTP
  read/traverse access across UIDs; it is not a pre-main crash handler.
- `process_ps4.cpp`: central `_exit` hook preserves the normal SDK exit
  handlers, then resolves `_Exit` from already-loaded `libSceLibcInternal`.
  This avoids the legacy SDK's refused libkernel exit (00.05 SIGSYS). Resolution
  failure reports through native debug output and waits for shell termination.
  Host contract tests pass; native successful shutdown is not yet verified.
- `audio_driver_ps4.*`: existing Godot mixer into native AudioOut, 48 kHz,
  signed 16-bit stereo, 256-frame buffers, including thread/port cleanup.
  Latency and headset routing require hardware measurement.
- `random_ps4.h`: native `libSceRandom` in <=64-byte chunks; crypto fails on
  native errors, never falls back to a predictable PRNG.
- `tls_ps4.cpp`: libc++ TLS destructor ABI, reverse order, reentrant callbacks,
  failure handling and normal main-thread cleanup. GDExtensions remain disabled
  until DSO lifetime management exists.

Game log: `/data/opensaber/godot/logs/opensaber.log`, after the engine loads
project settings. Log rotation limits file count, not bytes in one session.
The native debug output path is console-validated; the game file logger and
persistence are not. Native `getcwd`/POSIX directory errors still need fixing.

## Verified checks and remaining acceptance

- Initial headless source compilation reached linking; initial unresolved
  networking/TLS symbols were addressed. It was superseded by corrected ABI
  headers and the graphics build, not released as a playable application.
- Native Mesa driver compilation and executable link probe passed. The probe
  ELF is 26,665,320 bytes. It has not been executed on console here.
- Complete graphics-enabled Godot engine build passed, then a final incremental
  rebuild included native timing and boot-logging edits. Final symbol-preserving
  and weak-hook links plus OpenOrbis SELF conversion also passed.
- `check_ps4_elf.py` passed: correct architecture/PIE, aligned load segments,
  executable entry, native TLS and required FSELF symbols.
- The 78-MiB `GDOT00001` GPU diagnostic PKG passed all packager validation checks.
  Its extracted SELF and PCK match the exact originals byte for byte. Separate
  00.05 hardware capture now proves engine boot, native timing and rendered
  pixel readback, with four VideoOut flips and zero tracked driver resources
  after teardown. The subsequent crash is in SDK process exit, not draw/readback.
- Build-configuration guards, entropy and TLS host contract tests pass.
- Static Volk loader host test passes for ICD dispatch, version fallback,
  shutdown and reinitialization. This uses a mock ICD, not a GPU.
- `port/tests/ps4_runtime_test.gd` parses and deliberately exits 77 on a host.
  On console it checks native timing and a rendered 3D material via GPU readback.
  Run it with `--script res://port/tests/ps4_runtime_test.gd` and the game PCK.
  It is only a diagnostic; it does not replace the game's main scene.

Basic GPU rendering/readback is hardware-confirmed. The updated 15-second
00.07 test, sustained graphics, normal shutdown, audio, resource persistence and
complete original-game operation still need console testing. PSVR requires a native XR interface, optical/IMU/Move tracking,
real calibrated projections, stereo images and exclusive/coordinated VideoOut
ownership with the native reprojection service. Do not open an independent
second VideoOut handle or guess the eye calibration.

## Current build and licensing

The resumed build completed with exit 0 after 1:03:30.34. Follow-up incremental,
symbol-preserving and optional-weak-hook links passed. There is no active build
job to wait for. Logs are under `~/ps4-godot-port-research/`:
`ps4-vulkan-engine-final-incremental.log`, `ps4-vulkan-engine-self-link.log`,
`ps4-vulkan-engine-weak-link.log`, `godot-self-conversion.log`, and
`gpu-diagnostic-package-validation.log`.

Native artifacts are under `~/ps4-godot-port-research/native-output/`. The
`gpu-diagnostic-00.07/IV0000-GDOT00001_00-GODOTPS4GPU00001.pkg` application is strictly a
runtime/renderer diagnostic, not an Open Saber replacement or finished port.
The original game resource pack is separately preserved at
`~/ps4-godot-port-research/export/OpenSaber-current.pck`; its original song and
logging tests pass from an isolated pack. Full-game/VR integration remains pending.
`package_diagnostic.py` automatically exports the canonical runtime test with
our existing ARM64 Godot 4.3 under proot before copying the exact generated
`export/GPU-Diagnostic.pck` into the package. Both open SDK startup shims are
mandatory. 00.07 is shared under `/storage/emulated/0/projects/OpenSaberPS4-builds/00.07/`
and uploaded/hash-verified at `/data/pkg/Godot-GPU-Diagnostic-00.07.pkg`.

New platform code is MIT. `ps4/link.x` is explicitly GPL-3.0-only, derived from
the OpenOrbis script through the porting kit; its original notice remains intact
and the GPL text is included in `licenses/OpenOrbis-GPL-3.0.txt`. Godot, Mesa,
the compatibility overlay and their dependencies retain their own licenses and
notices. Do not describe all linked material as MIT or distribute a console
binary without the corresponding licensing review/notices.
