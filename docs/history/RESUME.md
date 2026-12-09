# Checkpoint — Godot PCK Loader (GDOT00001), separated workspace

## Current checkpoint after original-game work

The user confirmed the 00.16 hand-position hotfix is perfect. Loader/backend,
demos, games and preserved releases now live in `GodotPCKLoader/`, beside the
original game in `OpenSaberPS4/`. Active backend: `port/engine/ps4`; Termux alias
`~/godot-pck-loader`. The native Godot platform symlink was updated.

Standalone original-game builds use `ps4_app=opensaber` and OSAB00001; rebuild
`ps4_app=loader` before loader packaging. Both packagers reject the other app's
bootstrap. See `../README.md` and `../../OpenSaberPS4/PROGRESS_SUMMARY.md`.
No loader release or remote game selector was changed. Notes below are historical
milestones; their pending/retest statements are not the latest hand-placement status.

## Current 00.16 hand-position PCK (2026-10-24)

User confirmed both head and Move tracking work in 00.16, but hand blocks point
out in front of the physical controller; reference ../HANDPOSITIONGUIDE.png.
Scene-only root cause: each mesh centre Z=-0.08 m with 0.16-m length, so it extended
forward from the tracked point rather than back over the handle. Changed both
Marker local centres to +0.08 m, extending from 0 to +0.16 m in controller-local Z.
Native poses/head/camera/hand mapping unchanged; no arbitrary world-space offset.
This is visual model placement, NOT measured physical grip calibration. Physical
fit remains unverified; close/reconnect/latency also not implied by user acceptance.

Artifacts ../../builds/00.16-hand-position/: corrected PCK, source snapshot, guide,
checksums, delivery status. Use the existing installed engine 00.16, no new PKG.
Old 00.16 release remains unchanged. No selector write, launch or installation.
Tests extend actual XRController3D fixture to check mesh tip at tracked origin
and rear along local +Z for both rotated hands, plus existing scene lifecycle.
Source + exported PCK runs recorded under ~/ps4-godot-port-research/ as
move-hand-position-source-test.log, move-hand-position-export.log and
move-hand-position-packed-test.log. Native rebuild skipped: no native changes.

## Historical 00.16 (2026-10-24) — headset and Move subsequently console-confirmed

User confirmed the delivered 00.15 works, including 6DoF, and requested PS Move
support using ONLY ALVR-PS4 tracking. No claim of menu/close/comfort or Move
hardware acceptance from that report. Keep 00.15 as the working headset baseline.

Reference: nicolas-riera/ALVR-PS4 at 3889e303b9365422397c6570f0fde27aabf4b25f,
MIT client/src/move.cpp/.h. Downloaded references stay in private Termux research
alvr-move-tracking-reference/; no dependencies/new streaming client added.
Existing engine/ps4/psvr/LICENSE.txt retained. Broad imported Move wrapper was
replaced with ONLY discovery/state + existing tracker registration/poses/quality.
No buttons, battery/raw HID, haptics, manual LEDs or streaming prediction. Removed
hid.cpp from SCsub and added a build regression preventing its accidental return.

Changes:
- move.h/.cpp: two SDK slots for initial playing user, optional libSceMove 0x008f,
  retry opens/registers every 2 s, connect/reconnect. Fresh advancing samples with
  250-ms window, position/orientation quality6/9, finite pose and valid quaternion
  required. NONE/NOT_VISIBLE/unknown quality never held as tracked. Stop unregisters
  before Close/Term, retains resources on failure; polling cannot reopen after stop.
  ALREADY_INIT (0x80ee0002) borrows the service without terminating another owner.
- tracker.h/.cpp: bool tracker_unregister_device; unregister failures retain
  registration/handle, block eviction; tracker_stop unregisters all controllers
  before terminating/freeing. Duplicate live registration rejected; GetTime
  failures prevent stale result publication. Existing camera/HMD pipeline retained.
- xr_interface_psvr.h/.cpp: optional Move startup (failure leaves headset active),
  native-space default poses published to XRPositionalTrackers left_hand/right_hand
  by SDK slot0/1. No guessed physical handedness, grip/aim transform or prediction.
  Hands invalidated during shutdown and removed after successful cleanup.
- vr-demo/main.tscn: real XRController3D red/blue direction markers, default pose,
  show_when_tracked; hidden at startup and on pose loss. No head-relative attachment.
- tests/psvr_move_test.cpp: actual Move owner mocked SDK/tracker failure checks;
  psvr_tracker_test.cpp extended for real registry/eviction/time/cleanup errors;
  vr_demo_test.gd checks actual controller node transforms/visibility/loss/reconnect.

Native link and full UBSan/backend/config/package suites pass. Source scene test
passes; actual exported pack/SELF/layout/PKG verification recorded with release.
Artifacts: ../../builds/00.16/. Upload status JSON records what was actually sent.
No app launch/install or launch-selector change. Prior release hashes retained.
Both 00.16 engine and new demo are needed for Move markers; pair Moves to the same
playing user. Slot order may require swapping physical hands. Hardware Move
tracking and reconnect/close still need console testing; no mock proves those.

Logs: ~/ps4-godot-port-research/{psmove-tests,psmove-build,psmove-scene-test,
psvr-tests-00.16,psvr-build-00.16,vr-export-00.16,fself-00.16,package-00.16}.log.
Native SDK log remains /data/opensaber/godot/psvr-native.log, bounded to4MiB.
Do not import other ALVR subsystems to fix tracking.

## Historical 00.15 (2026-10-24) — headset and 6DoF console-confirmed

User reported 00.14 would not open/register as VR. Private logs under
`~/ps4-godot-port-research/native-log-00.14-investigation/` show engine/demo load,
PSVR XR registration, generic native initialization failure, continued DS4 connect;
no confirmed crash trace or failing SDK RC. Native log was absent (`log_init` had
no callers). Bounded kernel capture: 5 seconds/512 KiB, zero bytes. No relaunch.

Fixed:
- `package_diagnostic.py` now sets ATTRIBUTE=0x04004000 (supports/requires PSVR),
  matching native-reference Makefile. Actual 00.15 package SFO verified, not merely
  staging. Shell launch now requires PSVR; prior normal-app flag was wrong.
- `vr-demo/demo.gd` starts on first completed RenderingServer.frame_post_draw;
  Godot creates the real swapchain only on first screen drawing. Stop/exit cancels
  the pending one-shot. Native initialize preflights the shared-display lease.
- `xr_interface_psvr.cpp` calls log_init before SDK services and logs module load
  and initial-user lookup RCs. New diagnostics: /data/opensaber/godot/psvr-native.log
  (4-MiB cap); Godot log: /data/godot-userdata/psvr-demo-00.15.pck/logs/godot.log.
  This restores diagnostics; it does NOT establish the unknown old SDK failure.

Artifacts: ../../builds/00.15/ (engine PKG, newly gated demo PCK, matching symbols,
source, checksums and delivery status). Native link, backend UBSan, packaging tests,
FSELF/layout, package validation/extraction, actual ATTRIBUTE/versions/runtime and
SELF/PCK byte comparisons pass. Host tests of source/exported demo prove first-draw
gating and cancellation; fixture still skips rendering. Fallback HUD is 00.15.
All prior releases preserved. No app launch/install or selector write performed.

Use BOTH 00.15 engine + psvr-demo-00.15.pck for the next test. Existing selection
is preserved; delivery status records its hash. The old 00.14 demo still starts
too early and would now get the explicit lease-unavailable message (Cross retries
once TV has drawn). Don't confuse that with testing the new demo.

Logs in research: psvr-build-00.15.log, psvr-tests-00.15.log,
vr-first-frame-test-00.15.log, vr-export-00.15.log, vr-packed-00.15-test.log,
ds4-packed-00.15-test.log, fself-00.15.log, package-00.15.log and
package-00.15-extract.log. Raw console logs stay private, outside release archives.
Hardware/native startup still needs retest; read the new native log on failure.

## Historical 00.14 (2026-10-24) — console startup failed

User asked to continue until a working VR version. Native implementation is now
connected, not just the earlier fixture-driven scene. Artifacts:
`../../builds/00.14/` (PKG, demo PCK, symbols, source, checksums and delivery status).
FTP delivery completed for `/data/pkg/Godot-GPU-Diagnostic-00.14.pkg` and
`/data/godot-games/psvr-demo-00.14.pck`: temporary upload, complete read-back SHA-256
verification, then rename. Existing launch.txt was read/hash-verified unchanged.
No installation/launch, old-installer deletion, app/save changes. See delivery JSON.
00.11/00.12/00.13 releases remain unchanged. Console acceptance is still required;
compilation/fixtures do not establish a hardware-working build.

Implementation:
- `engine/ps4/psvr/xr_interface_psvr.{h,cpp}`: real PSVR XRInterface, module/service
  lifetime, calibrated views, tracked head, stereo readback and native frame end.
  Registered before Main::start; shutdown retries before Main::cleanup. Vulkan,
  enabled XR shaders and single render-thread path are required. Modules stay
  resident; failed teardown cannot free active display/device memory.
- `engine/ps4/psvr/compositor.cpp`: shared-VideoOut lease, native tiled outputs,
  119.88 Hz VR request and restoration of WSI's known initial Any/default request,
  verified against prior width/height/rate. No guessed current-mode-query ABI.
  If another future caller sets an explicit request, extend the ownership contract.
- Synchronous readback of two 512x512 RGBA8/BGRA8 layers into two native input pairs;
  write-combined publication fenced before enqueue. Private 11.00 HMD-library
  analysis verified obsolete-label clearing after its compute wait. Never reuse a
  busy slot; Mesa's wait helper does not observe this separate compute queue.
- `reproj_submit_stereo` now takes an aligned caller-owned retirement label. A
  failed SDK submit retains it busy until teardown. Stop/unset/finalize, blank
  scanout and drained ordinary/GPU flips precede native memory release.
- Camera/tracker partial initialization and failure cleanup now retain handles,
  allocations, camera state and thread ownership for retry; atomic stop signal.
- `sample_clock.h`: wait for advancing samples, reject stale/invalid epochs without
  comparing SDK timestamps against an assumed application clock epoch. Valid eye
  poses and positional/orientation quality required; no guessed optics/poses.
- `vr-demo/`: coloured stationary depth markers, once-only anchoring, tracking-loss
  blackout, Cross/start and Circle/stop. Ordinary fallback identifies 00.14 and
  does not start VR. Move/original-game integration remains later work.

Validation: native Godot link, real registration/submission symbols retained,
SELF/ELF loader layout, PKG validation, extracted payload/runtime byte comparisons
and extracted APP_VER/VERSION. Strict-warning UBSan ownership/mode/copy/label/clock
failure tests pass. The actual packaged fallback and separate exported stereo PCK
pass host scene tests; XR fixture skips rendering, not hardware proof. Expected
host fontconfig/dummy-mesh diagnostics persist. Private firmware references/tools
are outside project/source archives and are not shipped.

Logs under `~/ps4-godot-port-research/`: `psvr-xr-build.log`,
`psvr-xr-native-tests.log`, `fself-00.14.log`, `package-00.14.log`,
`package-00.14-extract.log`, `ds4-packed-00.14-test.log`,
`vr-demo-packed-00.14-test.log`. Delivery/selector backup details belong in
`../../builds/00.14/UPLOAD_STATUS.json`; do not infer installation or launch from FTP.

Next acceptance: install 00.14, connect/power PSVR + Camera, launch the stereo PCK;
verify world-locked stereo/rotation/translation and blackout, Circle/TV restoration,
then menu/return and Close Application once. Stop if uncomfortable; do not loop a
crash/hang. Only bounded private logs. Until this succeeds the working-version
objective remains unconfirmed; original Open Saber/Move is not implemented by the demo.

## Historical post-00.13 scene-only source and HMD cleanup (2026-10-24)

User confirmed all requested 00.13 console checks pass: fallback/input, PS menu/
return and Close Application. They then requested the VR demo. No new installer
or upload for the following work; preserved release artifacts remain unchanged.

New separate project: `vr-demo/` (`project.godot`, `main.tscn`, `demo.gd`,
`export_presets.cfg`, README). Uses XROrigin3D/XRCamera3D, XR shaders and the XR
viewport, stationary coloured depth markers, native-interface-only stereo gating,
once-only interface-pose anchoring, tracking-loss blackout, Cross/start and
Circle/stop, ownership-aware shutdown and retry. Does not guess optics or simulate
tracking. Existing fallback, selector and version remain unchanged.

**Still no native PSVR XR interface registration:** current engine shows the
explicit "interface is not registered" message, not headset output. This is the
scene/lifecycle half only, NOT a working VR demo. Safe module startup, reversible
mode switching, calibrated native XR callbacks and synchronized GPU eye transport
remain before activation. Do not fabricate a current-output-mode ABI or infer
texture reuse safety from a frame-start event.

Native prerequisite fix: `engine/ps4/psvr/hmd_stop` now returns bool and retains
handle/initialized state on close, terminate or symbol-resolution failure. Open/
init cannot overwrite live/pending ownership; reopen preserves a failed-close
handle. Another owner's already-initialized service is rejected rather than later
terminated. All canonical callers were checked; only the tests currently use it.
Zero-initialize HmdState and keep the module alive until stop returns true.

Checks passed: source and exported-PCK `tests/vr_demo_test.gd` lifecycle assertions
using a test-only XRInterfaceExtension fixture that skips rendering; all native
UBSan/backend/build/packaging regressions; new HMD failure/retry tests; native
Godot compile/link and ELF validation (92,120,704 bytes). The fixture is outside
the resource tree, not exported. No stereoscopic pixels/hardware tracking proven.
Host dummy-renderer null-mesh/fontconfig diagnostics remain.

Development PCK: `~/ps4-godot-port-research/native-output/PSVR-Demo.pck`.
Logs there: `vr-demo-test.log`, `vr-demo-export.log`, `vr-demo-packed-test.log`,
`psvr-vr-demo-backend-tests.log`, `ps4-vr-demo-build.log`. The linked workspace ELF
now reflects new HMD source; regenerate SELF before any future installer. It is
not the preserved 00.13 matching-symbols ELF. No package/version churn for this
incomplete runtime milestone.

## Compiled milestone — 00.13 (2026-10-24)

New package: `../../builds/00.13/Godot-GPU-Diagnostic-00.13.pkg`.
SHA-256: `6823261295930d98a839cd38022d6ba98e10862c6fbbf48ad4a8f562f70191a0`.
Matching symbols/source and checksums are retained beside it. Delivery status is
in `../../builds/00.13/UPLOAD_STATUS.json`. All 81,395,712 bytes were retrieved
from the temporary FTP upload and hash-verified before publishing as
`/data/pkg/Godot-GPU-Diagnostic-00.13.pkg` on `CONSOLE_IP:2121`.
The selector, games and older installers were not changed.

This packages the compositor-owner source milestone described below. Its translation
unit is a graphics-build input, but unused backend functions remain linker-stripped:
there is NO automatic native-service startup or VR activation. Runtime behavior is
intentionally the same fallback/external-PCK path as 00.12, apart from the 00.13 HUD
and explicit "PSVR compositor source compiled; VR not enabled" label. This is not
a VR-enabled or original Open Saber release. Ordinary HDMI modes remain unchanged.

Validation: strict-warning UBSan backend/lease/owner/descriptor/HMD regressions,
build-config and packaging tests; native engine build, SELF conversion and ELF/
loader-layout checks; PKG signature/hash validation. Extracted executable, PCK and
both SDK modules match staging bytes. Extracted SFO has APP_VER/VERSION 00.13.
The actual PCK extracted from the PKG passes host input/physics/HUD assertions.
Headless dummy-renderer null-mesh diagnostics remain; this is not a hardware pass.
No installation/launch/test by the assistant. User subsequently confirmed all
requested normal-display/input/menu/close checks pass; no PSVR rendering test.

Logs: `~/ps4-godot-port-research/{tests-00.13,ps4-00.13-build,fself-00.13,
package-00.13,package-00.13-extract,ds4-demo-00.13-test,ds4-packed-00.13-test}.log`.

## 00.13 source milestone — native compositor output owner

User confirmed 00.12 installation, YOMI falling back to the demo, PS menu/return
with rendering and controls intact, and clean close with no bugs/crashes. This
proves fallback/lifecycle behavior, not YOMI gameplay or Godot VR. The preserved
00.11 and 00.12 package/source/symbol artifacts remain unchanged.

Added `engine/ps4/psvr/compositor.cpp/.h`, graphics SCsub input, and
`tests/psvr_compositor_test.cpp` plus SDK mocks. The owner borrows Mesa's existing
VideoOut, parks scanout before TV image reuse, registers a pair of separate
1080p tiled VR buffers (option 7), and calls native reprojection setup. It retains
the actual registration group, not the first buffer index. Failure rolls back
through retryable reprojection stop, confirmed blank scanout (both ordinary and
GPU-pending flips drained), unregister, unmap, and physical-memory release. WSI
teardown can invoke the same callback; its context has static lifetime. It never
opens/closes VideoOut or changes the flip rate/output mode. Caller-owned libSceHmd
must remain loaded until compositor stop succeeds, including failed startup.

Conservative gate: only already confirmed 1920x1080 89.91/119.88 Hz is accepted;
ordinary TV modes are rejected unchanged. The reference prototype changes HDMI
mode without saving/restoring it. SDK mode-snapshot functions are untyped and the
available public reference lacks their implementation, so do not guess that ABI.
Next prerequisites: verify complete output-mode save/switch/restore, connect native
module initialization/lifetime, synchronized eye-image/fence lifetime and XR.
There is still no automatic compositor activation from Godot. Do not package this
as VR. Keep all shipped version archives immutable when preparing later packages.

Validation: all commands in `tests/PSVR.md` pass, including the new real-owner
UBSan test with failure injection at each startup/cleanup stage. Native Godot
compile/link passed with the new owner translation unit. This source is now saved
in the 00.13 release snapshot; no console test yet. Initial source-stage logs in
`~/ps4-godot-port-research/`:
`psvr-compositor-owner-tests.log` and `ps4-compositor-owner-build.log`.

## Upload follow-up — 00.12 (2026-10-24)

User authorized upload to `CONSOLE_IP:2121`. Uploaded only the 00.12 package to
`/data/pkg/Godot-GPU-Diagnostic-00.12.pkg` via a temporary file; RETR verified
81,395,712 bytes and SHA-256
`223cebb87d72f67f0f476cd4b27622f1c1863c35e7a1e298c882093267c94e5d`
before rename. Receipt: `../../builds/00.12/UPLOAD_STATUS.json`. No selector/game
changes, older-package deletion, installation, launch or console test. Source and
symbol archives remain the immutable snapshots saved at compilation time below.

## Compiled milestone — 00.12 (2026-10-24)

The user requested continued work until a new build compiled. This milestone is
complete: `../../builds/00.12/Godot-GPU-Diagnostic-00.12.pkg`, with matching
`godot-00.12-symbols.elf.gz`, `port-source-00.12.tar.gz` and SHA-256 checksums.
00.11's three preserved artifacts were rechecked OK and were not overwritten.

What changed:
- Canonical `engine/mesa/psvr_display.h/.inc` plus
  `engine/patches/mesa-psvr-shared-display.patch` add a render-thread-only lease
  of Mesa's existing VideoOut. No independent second VideoOut is opened for VR.
- Acquisition validates the owner, requires a single live scanout, and drains
  GPU work and pending TV flips. While leased, WSI still reaches SubmitDone but
  does not TV-copy/flip, and compositor flip counts cannot pin TV swapchain images.
- Release requires successful caller-provided compositor cleanup; failure retains
  ownership. Destruction retries cleanup, retaining memory and reaching the frame
  checkpoint between retries. A permanent failure parks teardown until shell close.
- Graphics SCons builds now compile all eight imported hardware units and the
  private descriptor bridge using the pinned Mesa compile command. Headless builds
  exclude them. Unused backend functions are still garbage-collected by the linker.
- 00.12 package includes the imported native backend's MIT notice. Its fallback
  HUD/log identifies 00.12 and explicitly says VR is not enabled.

Validation: native Mesa build and Godot engine link; SELF conversion and ELF/loader
layout; PKG hashes/signatures; extracted SELF, PCK, SDK runtime pair and native
license byte comparisons; extracted SFO versions are 00.12. CPU/mock regressions
in `tests/PSVR.md` all pass with UBSan. Actual exported fallback PCK passes the
host DS4 event/movement/HUD test; headless dummy-renderer null-mesh diagnostics
remain and do not establish graphics correctness. No upload or PS4 test occurred.

Next (NOT complete): implement a compositor owner that registers separate output
buffers on the borrowed handle and can restore TV mode on release; synchronized
eye-image lifetime/fences and reprojection submissions; calibrated Godot XR
registration; native module/service startup and cleanup. There is no production
lease-acquisition caller or active Godot PSVR rendering in this build. Do not
sample TV swapchain images using this lease: it conveys VideoOut ownership only.

Logs under `~/ps4-godot-port-research/`:
`mesa-psvr-00.12.log`, `ps4-psvr-00.12-build.log`, `psvr-00.12-tests.log`,
`package-00.12.log`, `extract-00.12.log`, `ds4-demo-00.12-test.log`.

## Earlier resume follow-up — 2026-10-24 (historical)

User authorized development to resume. The pause notes below are historical.

- Verified `builds/00.11/SHA256SUMS.txt` against the package, matching symbols and
  source archive: all three OK; no baseline artifacts changed.
- Hardened `engine/ps4/psvr/reproj.cpp/.h` before connecting shared VideoOut:
  startup failure rolls back allocations/initialization; shutdown now returns
  `bool` and retains ownership on failed stop, unset, finalize, unmap, release
  or event-queue deletion so cleanup can be retried. All required entry points
  are checked before allocating. Duplicate starts and invalid sizes are rejected.
- Added `tests/psvr_reproj_test.cpp` and `tests/mock-psvr-reproj/` with injected
  startup/cleanup failures and restart checks. Host test passes with
  `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`;
  target PS4 SDK syntax compilation of `reproj.cpp` also passes.
- This is a prerequisite, NOT the shared-VideoOut integration itself. There are
  still no Godot runtime callers of this backend. The future display owner must
  require `reproj_stop()` success, including after failed startup, before releasing
  output buffers, unloading the HMD module or returning output to Mesa.
- Next: shared Mesa/VideoOut ownership, synchronized stereo image lifetime, then
  Godot XR registration. No package/build/upload/console test was performed.

Host regression (run from `game/port`; executable must live in Termux storage):

```sh
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-reproj \
  tests/psvr_reproj_test.cpp -o "$HOME/psvr-reproj-test"
"$HOME/psvr-reproj-test"
```

## Previous paused checkpoint (historical)

**Read [../../history/PROGRESS_SUMMARY.md](../../docs/history/PROGRESS_SUMMARY.md) first.** Written
2026-10-24 at the user's request; it supersedes conflicting historical notes.

- User explicitly confirmed 00.11 closes without crashing. Preserve that package,
  source snapshot and matching symbols; do not overwrite them with VR changes.
- Priority returned to PSVR/Open Saber using OSAB00001 hardware source, not
  Godot 3 expansion. The separate EGL/GLES dependency build completed exit 0;
  no Godot 3 runtime has been produced.
- Copied eight native hardware units into engine/ps4/psvr; target syntax checks
  pass. Calibration/error-cleanup host tests pass after removing guessed FoV
  from the Godot copy and resolving its SDK math-header issue.
- Native sampled-image descriptor bridge and tests compile/pass against pinned
  RADV. It is not yet a synchronized stereo handoff or active Godot XR interface.
- No new package/upload was produced. Next work: shared VideoOut ownership and
  GPU/image lifetime coordination, then a calibrated native Godot XR scene.
- No compiler or capture was active at pause. Do not resume automatically from
  the old instructions below; user requested a pause and summary.

## Historical user requests and notes (superseded by the checkpoint above)

Prepare Squash the Creeps for the user's phone editor (Godot4.3/Mobile), then
build native controller support, then move on to games. This sequence is now
explicitly requested; do not claim the pre-existing menu-close crash is fixed.
Native VR and the full original Open Saber remain the final goal. The user moved
them into godotstuff; they are now grouped as:

`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/`

- `game/`: original Godot game, PS4 engine overlay and `port/demo-3d/`.
- `native-reference/`: earlier working native prototype; hardware reference only.
- `builds/`: versioned test PKGs, checksums, notes and upload receipts.
- `games/SquashTheCreeps/`: editable official-demo project and exported PCK.
- `README.md`: workspace guide. `PROJECT-NOTES.txt`: archived earlier layout.

Home links `~/open-saber-godot-ps4` and `~/open-saber-ps4` now target game and
native-reference. The private engine platform link still resolves correctly.
Packager derives the builds directory from the actual project location.
Tools, native executables and raw console logs stay PRIVATE: Android shared
storage is noexec and the logs contain unrelated system data. Historical notes
and upload receipts retain their original pre-move paths.

## New request: additional engine versions — start with Godot3.5.1

User asked for more versions after the YOMI compatibility diagnosis. Began
3.5.1prerequisites, NOT a header bypass. Official3.5.1source pinned to
6fed1ffa313c6760fa88b368ae580378daaef0f0 in private research/godot-3.5.1.
Found existing Orbis EGL + Zink route in Mesa. Separate build-orbis-gl configured
and real low-priority2job compilation started (8hourlimit); working4.3runtime
and build-orbis untouched. See port/engine/GODOT3.md for exact paths, status and
remaining scope. Check godot3-gles-build.exit/log before continuing. No Godot3
platform/runtime package exists yet; no additional version is claimed working.
YOMI still independently needs tbfg source/PS4 native port. No selector changes.
00.11close test is still pending; do not ship another package just for libraries.

## Latest candidate: 00.11 — kernel-confirmed close cause addressed, hardware test pending

User confirmed Squash runs in00.10. Closing still crashes. Private capture
~/ps4-godot-port-research/console-check/klog-00.10-yomi-close.txt identifies
`CPU_FAULT_SUBMITDONE_TIMEOUT_IN_SUSPEND_ASYNC`, error0xa0d0c00a, and
`submitDone() is not called`. This is a GPU suspend checkpoint failure, not
proof of a resource teardown or exit-syscall failure.

Existing Mesa wsi_orbis.c already has a per-present sceGnmSubmitDone AFTER its
GPU wait, gated by ORBIS_SUBMIT_DONE, default off. display_server_ps4.cpp now
requires setenv(ORBIS_SUBMIT_DONE,1) BEFORE context initialization and fails
creation if it cannot set it. process_ps4.cpp also reaches the checkpoint before
every16.667ms parked wait; failures logged once. NO per-command-buffer calls,
forced/timed exit, or Mesa fork changes. Explicit game quit still parks.

pack_ps4.cpp now reports detected incompatible engine/PCK version. Native main
passes fallback reason via GODOT_PS4_PACK_STATUS; fallback HUD displays it.
Actual YOMI: Godot3.5.1/PCK1,5,452entries; NativeScript classes reference
res://lib/lib.tres -> Windows tbfg.dll + vcruntime140.dll or X11 tbfg.so. No
PS4 implementation. Steam files alone are not enough for a straightforward port;
need compatible Godot3runtime/renderer and native-library source/PS4 build.
Details: workspace games/YOMI-Hustle-COMPATIBILITY.md. No assets or Steam files
modified or redistributed. Small GitHub searches found no applicable source;
not proof none exists. Do NOT remove the safety check or claim YOMI runs.

00.11 native link/SELF/ELF/package/extraction and actual-PCK host HUD/DS4 tests
PASS. UBSan legacy header/message tests and exit-loop GPU/headless tests PASS.
Package: builds/00.11/Godot-GPU-Diagnostic-00.11.pkg, SHA256
`ef4af3f04cbce6ae5f1616626ae3e9a07ddefa41164c71b66ae4254289463ca1`.
Uploaded to /data/pkg via .part, RETR/SHA256 checked and renamed. Receipt in
builds/00.11/UPLOAD_STATUS.json. ONLY older remote00.10installer removed;
local history/apps/saves preserved. User's launch.txt remains exactly
`YOMI_Hustle/YourOnlyMoveIsHUSTLE.pck` so expect explanatory fallback, NOT YOMI.

NEXT: user installs11, renders, opens/returns from PS menu then closes ONCE.
Do NOT claim this resolves close until console confirmation/logs. Bounded
read-only klog capture PID/file are in private console-check/klog-00.11-capture.*;
started for15minutes/8MiB, no unbounded worker. Retrieve logs if capture ends.
Native compiler idle. Original Open Saber VR/Move goal remains unfinished.

## Previous release: 00.10 — external Squash PCK confirmed working

User confirmed00.09works and requested PCK support.00.10compiled/linked,
converted to SELF and passed ELF/package/extraction checks. Local candidate:
`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/builds/00.10/Godot-GPU-Diagnostic-00.10.pkg`
SHA256 `91af0005c3e801730a3bb828871380f70c2485fdfb4341254a0ef0e446f68613`.

Read `/data/godot-games/launch.txt` at startup, select its validated relative
PCK path via native `--main-pack`, and boot that project's own settings, main
scene and autoloads. No GUI, scene hot-swap or native GDExtension/C# support.
Missing/bad selection/header/save directory falls back to bundled DS4 demo.
PCK header preflight is not complete corruption validation; use trusted packs.
OS_PS4 now receives a per-pack user:// path under `/data/godot-userdata/`.
Existing data is preserved; different relative pack paths use different folders.
Force a per-game `logs/godot.log` with stock Godot's `--log-file`; it is overwritten
at next launch. Frontend boot.log stays `/data/opensaber/godot/boot.log`.
Implementation: `port/engine/ps4/{pack_ps4.h,pack_ps4.cpp,godot_ps4.cpp,os_ps4.h,os_ps4.cpp,SCsub}`.

Host UBSan `port/tests/pack_ps4_test.cpp` passes invalid paths/config/headers,
file-size/index-count bounds, fallback, save separation/preservation and real
Squash PCK. Isolated Godot4.3 Squash gameplay test passes with CLI log override;
host teardown still reports two retained resources (not a clean shutdown pass).
Native full link, SELF conversion, loader checks and package validation pass;
final extracted SELF/PCK/both SDK runtime shims match staging. Exact symbol ELF
and port source snapshot are saved in builds/00.10 for matching-version debugging.

User requested upload; FTPCONSOLE_IP:2121 reconnected successfully. All8files
uploaded via .part, SHA256-verified by RETR, then renamed:00.10PKG to /data/pkg,
Squash PCK + licenses/README/SOURCE.json to /data/godot-games/SquashTheCreeps,
then launch.txt published LAST. Selector: `SquashTheCreeps/SquashTheCreeps.pck`.
Receipt builds/00.10/UPLOAD_STATUS.json has selector_published=true,error=null.
Removed ONLY older remote /data/pkg/Godot-GPU-Diagnostic-00.09.pkg after complete
verification. Local00.09history/symbols and installed apps/saves were untouched.
User subsequently confirmed Squash works, then reported YOMI fallback and close
failure.00.10is a game/input baseline, not a stable close baseline. See00.11above.
No auto-exit or force-quit was added; local00.10package/symbols are preserved.

## Last console-confirmed input baseline: 00.09

Shared package:
`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/builds/00.09/Godot-GPU-Diagnostic-00.09.pkg`
SHA-256: `df42dcf3e04b5da5e12ba72a6d76ab4c39863cd4c1f185a1c196b712c839b36b`.
Same titleGDOT00001; install over00.08. No auto-quit or quit button added.

Native JoypadPS4 uses ScePad for initial user's one DS4. Standard Godot identity
mapping/events: face/D-pad/shoulders/Options/stick-click/touchpad-click, both
sticks, L2/R2, connect/disconnect/state release and bounded reopen retry.
No rumble, touch coordinates, gyro, PS/Share interception or multiplayer.
DisplayServerHeadless ALREADYdispatches and flushes Input events correctly;
no extra display-server event bridge was necessary. OS polls before process_events.

Demo controls: LStick camera orbit/zoom; RStick cube position; Cross launches
ball; Circle toggles cube spin; Square resets/wakes ball. HUD shows connected
pad count, received press count, last button and analog trigger values.
ClosingCE-34878-0 is STILLUNRESOLVED; don't repeatedly request close tests.

Native incremental build/SELF conversion/ELF layout/package validation pass.
Extracted SELF/PCK/runtime pair/license files match staged bytes. UBSan checks
all256stick/trigger values and button masks; tests caught/fixed a rounding error
that put full trigger above1. Source and isolatedPCK Godot4.3 tests pass actual
button dispatch, ball impulses/reset/wake, spin toggle, cube movement and HUD.
Dummy-renderer mesh warnings remain during host teardown; NOT a GPU test.
User confirmed physical input works. Reconnect/trigger-edge checklist and audio
were not separately reported. See workspace builds/00.09/CONSOLE_RESULT.md.

User re-enabled FTP; upload toCONSOLE_IP:2121 SUCCEEDED and was SHA-256
verified by RETR before publishing /data/pkg/Godot-GPU-Diagnostic-00.09.pkg.
Removed ONLY /data/pkg/Godot-GPU-Diagnostic-00.08.pkg after verification;
local history and installed games untouched. Receipt: builds/00.09/UPLOAD_STATUS.json.
User subsequently installed/tested00.09and confirmed it works.
Squash PCK/attribution were NOT uploaded in this package-only transfer.
No active capture/compiler remains. Latest native log: private ps4-ds4-build.log.
Exact00.09ELF/OELF/SELF saved privately in
~/ps4-godot-port-research/native-output/engine-00.09-symbols.tar.gz.
Use matching-version symbols for crash analysis;00.09addresses differ from00.08.
Canonical port-source snapshot: workspace builds/00.09/port-source-00.09.tar.gz.

## Prepared game — Squash the Creeps (not PS4-ported yet)

Workspace games/SquashTheCreeps contains project/project.godot, a1.7MiB exported
SquashTheCreeps.pck, source pin/attribution/readme/checksum. Official demo sources
are pinned in SOURCE.json; gameplay scripts unchanged. Project uses Godot4.3
Mobile and adds left-stick bindings to the original movement actions.
Open project/project.godot in Android editor; keyboard/gamepad, no touch buttons.
PCKSHA256:8e811ce7644d06289fa8d0995ad5d6b6c595b14e69e97c8d0ac56aadbe1f8e54.
Source and isolatedPCK tests pass main scene/autoload/Vorbis, physics, movement,
jump, enemy spawning and loss UI. Source run retains two resources at shutdown;
latest isolatedPCK run can also retain two resources. No native Squash gameplay
or audio claimed.00.09boots its own test;00.10implements external selection,
but is not yet on the PS4 or hardware-tested.

## Last console-tested rendering baseline: 00.08

Built, validated and UPLOADED/HASH-VERIFIED. User installed and confirms the
3D demo runs well, BUT closing the app crashes with CE-34878-0. User confirms
crash reporting does NOT get stuck now; the code alone is not a root diagnosis.
Native logs confirm59–60FPS
through50seconds with106floor contacts. Treat it as rendering/physics baseline,
NOT a fully stable or clean-shutdown release. See builds/00.08/CONSOLE_RESULT.md
relative to the workspace.

Shared: `/storage/emulated/0/projects/godotstuff/OpenSaberPS4/builds/00.08/Godot-GPU-Diagnostic-00.08.pkg`
SHA-256: `b1f801864c6681e2e02d887b05aece45f38a792e0a8a312114d965647a79cd9d`
Title: Godot PS4 3D Demo; ID GDOT00001, not working prototype OSAB00001.

Native artifacts: `~/ps4-godot-port-research/native-output/gpu-diagnostic-00.08/`.
ELF is 92,101,392 bytes. Native relink, conversion, 32-byte TLS/BSS/entry layout
checks, package validation and extracted SELF/PCK/two runtime comparisons pass.
Full ELF and SELF now include containment; they are no longer the 00.07 engine.

New scene: lit floor/spinning red cube, green rigid body, orbit camera, FPS/time/
contact-count HUD. No controller, audio test, VR or automatic quit. Logs every
10 seconds. Host Godot4.3 240-physics-frame self-test passes actual floor
collisions, animation, camera, HUD and keeping the ball above the floor. Host
uses dummy rendering and emits known mesh cleanup warnings, so no GPU pass
for the new lighting/UI/physics is claimed. The same host self-test also passes
against the FINAL PKG-extracted resource pack. Packaging and native build-config
tests pass again after the workspace consolidation.

`package_diagnostic.py` stages canonical `port/demo-3d/`, exports the resource
pack automatically, includes both open SDK startup shims and copies the PKG
to workspace builds. Host-only self_test.gd is excluded from the exported pack.

User reenabled FTP. Upload to CONSOLE_IP:2121 SUCCEEDED, hash verified by
RETR before publishing /data/pkg/Godot-GPU-Diagnostic-00.08.pkg. Removed ONLY
older /data/pkg/Godot-GPU-Diagnostic-00.07.pkg after verification.
`builds/00.08/UPLOAD_STATUS.json` records uploaded=true, remote_hash_verified=true,
stage=complete. Upload does NOT install the update: user must install 00.08
before launching the existing app. No active capture or compiler remains.
Do not repeatedly launch 00.07.

## Safety and confirmed console evidence

00.05 booted Godot4.3/Vulkan1.3.359 on PlayStation4 Liverpool, displayed the red
cube and passed GPU pixel readback. 00.07 sustained 904 flips (~15 seconds),
then released all tracked GPU resources. Boot log reached Shutdown exit=0.

Both old libkernel _exit and attempted native-libc _Exit end in SIGSYS. 00.07
resolved native libc but its call ultimately hit the same refused exit. This
is a shutdown fault, not a failed cube draw. User reports PS4 crash reporting
can hang at "checking error status", forcing reboot/rejailbreak. Do not ask
for more 00.07 launches. FTP chmod0755 change DID enable boot/project log reads.

Candidate00.08 removes console auto-quit on success/failure. Central _exit now
logs its code and sleeps for shell termination instead of calling either
refused exit API. Mock/UBSan checks pass for status and sleeping. THIS IS ONLY
CONTAINMENT, not implemented normal shutdown or a guarantee against other
console hangs. Still review PS4-managed SystemService lifecycle before exit
features; don't reintroduce raw/native-libc exit.

Private evidence: `~/ps4-godot-port-research/console-check/`
- `klog-confirmed-gpu-pass-exit-sigsys-00.05.txt`
- `klog-confirmed-gpu-pass-exit-sigsys-00.07.txt`
- `boot-00.07.log`, `gpu-00.07.log`
- Earlier `klog-confirmed-fios2-00.03.txt`, `klog-confirmed-libc-00.04.txt`.

Read-only klog is at PS4 port3232; capture_klog.py is bounded15min/16MiB.
The previous capture was STOPPED before reboot. Read and verify its PID file
before signaling any process; PIDs can be reused. Start fresh only when user
is ready. Backlog isn't evidence of a new-version run. Keep raw logs private.

## Remaining work / next actions

1. Upload and user test completed: native3D/physics works; shell closing crashes.
   Don't request repeated launches/closures. Preserve00.08 PKG and bump release
   version before future experimental packages. Never delete installed apps,
   unrelated packages, save data or local history.
2. Controller candidate is built per user's latest request, not console-proven.
   Upload/test it once FTP is reachable; then proceed to games. Lifecycle/
   suspend/close investigation remains OPEN before declaring stability. Retrieved
   boot/project logs and bounded kernel capture; current boot entry lacks a
   Shutdown marker, so normal Godot cleanup wasn't logged. Kernel capture has
   PID0xb5 coredump progress but lost the initiating signal. Do NOT assert this
   is the same timed-exit SIGSYS. Clarify normal error screen versus stuck crash
   reporter; capture a fresh initiating fault only in a coordinated test.
   Native reference Dolphin probe-gnm/main.cpp:524-525 uses
   sceSystemServiceLoadExec("exit",nullptr), a programmatic-exit candidate, not
   proof of a fix for shell close.00.09does not change the exit path.
3. Proper PS4-managed lifecycle; native directory backend. Current getcwd
   failures prevent shader cache creation and must be fixed, not hidden.
4. Stable interactive Godot3D (input/audio/persistence), then calibrated native
   PSVR/Move scene, then original Open Saber scenes/gameplay/custom songs.

## Additional requested feature — external Godot game loading

User asks whether other games can be imported via a folder/project.godot,
without a separate port each time. Not implemented in00.08. Feasible scope:
matching Godot4.3/GDScript exported PCKs, selected BEFORE engine startup through
Godot's existing --main-pack support, not hot-switching arbitrary running
projects. Raw project.godot alone is not the game: source assets commonly need
editor import first. Raw projects/folders require imported resources or host
export; no promise of a console editor/importer. Native extensions/C#, other
Godot versions, unsupported rendering/input/platform features still need work.
Generic games need isolated user/save directories; current OS path is shared.
Only load trusted packs: GDScript is not sandboxed from accessible filesystem.
Latest requested sequence: native input candidate, then games. Keep shutdown/
close and filesystem fixes open; do not imply input fixes them. VR follows.

## Big-picture goal and important constraints

Preserve the complete original Open Saber Godot4 project (upstream
64200ad3572b634ae57159e234e87b5e3e5d96eb), not the earlier C++ practice remake.
Native PSVR with two Moves and custom songs remains the final goal. Full game
PCK is separately preserved in private export/OpenSaber-current.pck; host song/
logging tests pass, but complete native gameplay has not run.

OpenOrbis SDK runtime package MUST include BOTH open libSceFios2.prx and
libc.prx. Missing modules caused confirmed earlier startup errors. Existing
packager tests/manifest guard prevent omission. Corrected create-fself preserves
BSS gap; source linker uses TLS alignment32; the ELF needs its ordinary symtab.
Never fake strong imports or remove entropy/TLS/error handling to make it link.

New platform code is MIT; linker script/runtime dependencies have their own
licenses. Native Git has previously failed on shared storage with Invalid path
'/storage/emulated': No such file or directory. Source/builds work through home
links; private backups remain under private-project-backups. Do not delete
those backups or change global Git security settings as a workaround.
