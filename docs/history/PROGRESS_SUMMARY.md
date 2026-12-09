# Godot PCK Loader / GDOT00001 — separated-project checkpoint

## Current state after separation and first original-game candidate

Loader/backend/demos/games/preserved releases now live here in `GodotPCKLoader/`.
Original game and OSAB00001 packaging live next door in `OpenSaberPS4/`.
The user confirmed 00.16 head/Move tracking and the hand-position hotfix is perfect.
No loader package or remote launch selector was changed during separation.
Moved 00.11/.12/.15/.16/hotfix checksums were reverified.

Canonical shared engine platform is `port/engine/ps4`. Its native-workspace
symlink and `~/godot-pck-loader` alias were updated. Use `ps4_app=loader` for this
app; `ps4_app=opensaber` produces the standalone bootstrap. The workspace ELF
currently contains standalone Open Saber. Both packagers reject the other
application's bootstrap. Loader packaging's delivery path was fixed for this layout.

Open Saber 01.01 / OSAB00001 is built, host/PKG validated and uploaded, NOT yet
console-verified. It does not use this app's PCK selector. See
`../OpenSaberPS4/PROGRESS_SUMMARY.md` for that active objective, and `README.md`
for the new folder layout. The following combined-workspace notes are historical;
old paths and pending-hand-fit statements are superseded by this section.

Recorded: **2026-10-24**. **Update: the user authorized development to resume.**
The sections below describe historical checkpoints unless updated here.

## Next milestone — original Open Saber as OSAB00001

User explicitly confirmed the next phase after finishing hand placement: make the
original Open Saber game run as its own OSAB00001 application, NOT as the
GDOT00001 PCK loader. Preserve GDOT00001 as the separate working diagnostic app.
This is a future milestone, not confirmation of the hand-position hotfix or
permission to overwrite/uninstall the existing OSAB00001 prototype now. Before
replacement, preserve its known-working package, matching source/symbols and saves.
Reuse the working Godot native PSVR/Move backend; do not create a replacement game.

## 00.16 hand-position PCK fix — native headset and Move tracking confirmed

The user reports 00.16 head tracking AND PS Move support work on console. The
reported defect is hand-block placement; see HANDPOSITIONGUIDE.png at project root.
The existing blocks were deliberately forward pointers, extending local -Z from
0 to -0.16 m. Both mesh centres now move from -0.08 to +0.08 m: blocks extend
back along controller-local +Z over the handle, with front end at tracked origin.
No native tracking, camera/head offset, SDK hand assignment or calibration changes.
This is a visual scene correction, not a calibrated model/grip pose. Physical fit
still needs user confirmation; no measured transform can be extracted from the guide.

PCK-only delivery: builds/00.16-hand-position/PSVR-Demo-00.16-hand-position.pck.
Use existing engine 00.16; no new PKG/reinstall. Old 00.16 engine/PCK/symbols/source
remain immutable. Native rebuild is unnecessary. Source/exported-PCK fixture tests
check both block ends against tracked origin/local +Z for rotated hands, plus
existing tracking loss/reconnect/lifecycle. FTP status records actual verification;
no selector change or app launch/install. Keep raw logs private.

## Historical 00.16 — first PS Move tracking-only candidate (subsequently confirmed)

The user confirmed 00.15 works and 6DoF works on console. This establishes headset
rendering/tracking, not Move, comfort, or active-service menu/close tests. 00.15 is
preserved as the known-working headset baseline.

Per user request, only ALVR-PS4 tracking is reused. Reference commit:
3889e303b9365422397c6570f0fde27aabf4b25f, MIT client/src/move.cpp/.h;
existing engine/ps4/psvr/LICENSE.txt retained. No ALVR streaming, network, audio,
renderer, battery/raw HID, rumble/manual LEDs, inputs or latency prediction added.

00.16 replaces the unused broad Move wrapper with a tracking-only owner:
- Optional libSceMove, two playing-user SDK slots, late connection/reconnect and
  registration retries; no Moves/service leaves working headset VR active.
- Existing native camera/IMU tracker supplies the measured default controller
  poses in headset tracking space. Quality, finite position/quaternion, advancing
  timestamps and 250-ms freshness gate pose publication; lost/occluded controllers
  hide instead of falsely retaining tracking. No extrapolation/grip/aim offsets.
- Godot XRPositionalTracker names left_hand/right_hand map SDK slots 0/1; not
  physical handedness detection. Demo XRController3D red/blue direction markers
  demonstrate both translations and rotations; markers follow no head anchor.
- Imported unregister now returns bool and retains ownership on failure. Failed
  unregister blocks priority eviction/close/termination; shutdown retries and never
  silently frees service-owned controller state. Close/term retain handles too.
- Raw-HID compilation removed. Existing headset output/retirement/checkpoints and
  PSVR SFO flags retained. Missing Move service is optional, never faked poses.

Native engine compile/link, UBSan backend/failure suites (new Move owner and real
tracker registry), metadata/build configuration, source scene and actual exported
PCK checks pass. Scene fixture tests both real XRController3D transforms and
tracking-driven hide/reconnect. These are NOT physical Move acceptance.
Artifacts: builds/00.16/; delivery status records actual FTP verification status.
No selector/launch/install changes are performed. Use both new engine and demo to see Move markers.
Pair both Moves to the playing PS4 user; slot order may require swapping hands.
Hardware Move tracking, connection/close behavior and latency still need retesting.

## Historical 00.15 — startup/metadata fixes; headset and 6DoF console-confirmed

User reported 00.14 does not open/register as VR. Private FTP log inspection
confirms engine and PSVR-demo load, XR registration, then generic native startup
failure. No SDK error file existed: `log_init` was never called. A 5-second,
512-KiB-bounded kernel read captured zero bytes; no missing SDK code was recovered.
Do not claim a confirmed HMD/tracker failure code or a proven engine-launch crash.

Definite defects corrected in 00.15:
- SFO ATTRIBUTE was 0. Now 0x04004000, matching the working native prototype's
  supports/requires-PSVR bits (14/26). **PSVR is now required for shell launch.**
- Godot screen_create makes a wrapper, not a real swapchain; Vulkan creates it at
  first screen draw. Scene `_ready` previously attempted the lease too early.
  The new demo starts after first frame_post_draw, cancellable on stop/exit; the
  native API preflights display availability before initializing SDK services.
- Native logging now starts before SDK calls at
  `/data/opensaber/godot/psvr-native.log` (4-MiB cap), including module-load and
  initial-user lookup RCs. Existing native diagnostics can finally be retrieved.

00.15 native link, backend UBSan tests, FSELF/layout/PKG validation, actual extracted
ATTRIBUTE/version and runtime/payload comparisons pass. Source and actual exported
PCK tests include first-draw gating/cancellation. Artifacts: `builds/00.15/`.
Delivery JSON records FTP status; no app launch/install or launch.txt changes.
00.11–00.14 preserved. Next console attempt must use BOTH the 00.15 engine and
`psvr-demo-00.15.pck`; native startup/headset output remain unconfirmed. If it fails,
retrieve the new native log plus the per-pack Godot log, not just the boot logger.

## Historical 00.14 — native XR candidate; startup failed on console

User requested continuing to a working headset version, not another scene-only
checkpoint. The native path is now implemented and compiled/linked: real PSVR XR
registration before project start, owned HMD/camera/tracker service startup and
retryable teardown, calibrated per-eye poses/projections, two 512x512 eye images
and native reprojection. The separate `game/port/vr-demo/` PCK exercises it; the
ordinary fallback stays TV-only. No MobileVR, guessed IPD/FoV or Move/gameplay yet.

The compositor exclusively borrows Mesa's fresh VideoOut. It can request the
prototype's 119.88 Hz VR mode, then restore the handle's known original Any/default
request and verify the original resolution/rate. No current-mode getter ABI was
invented. Private analysis of the console's plaintext 11.00 HMD library established
obsolete-input label retirement after the service's own compute-completion wait.
Two separate input pairs are copied from synchronous Vulkan readback; busy slots
are dropped, never overwritten. Direct-memory publication is fenced. Do not use
Mesa's GPU-idle helper as proof of HMD-queue completion.

Tracking must advance and supply valid calibrated eyes/quality. Freshness is based
on sample arrival, not an assumed common timestamp epoch. Missing/lost/stale
tracking is blank/black. Stop/finalize and confirmed blank scanout with drained
flip queues precede frees; pending failures retain ownership/modules and retry
before engine/device destruction. SubmitDone remains at native frame end.

Artifacts are under `builds/00.14/`: engine PKG, separate demo PCK, matching symbols,
source snapshot, checksums, README and delivery status. Native build, SELF/layout,
PKG validation/extraction, actual payload/runtime comparisons, UBSan failure tests
and actual exported-PCK host checks pass. Host XR fixtures skip rendering and do
NOT prove PSVR pixels, mode restoration, comfort or active-service shell close.
**00.14 still needs a console run; do not label it hardware-working yet.**
FTP delivery completed: engine `/data/pkg/Godot-GPU-Diagnostic-00.14.pkg`
and `/data/godot-games/psvr-demo-00.14.pck`, both uploaded as `.part`, fully
retrieved/hash-verified, then renamed. Existing launch.txt was verified unchanged;
no package installation/launch, old-installer deletion or app/save modifications.
See `builds/00.14/UPLOAD_STATUS.json`.
Previous 00.11/00.12/00.13 package/source/symbol archives remain preserved. No raw
firmware analysis files are included in source/distribution archives.

See `game/port/engine/README.md`, `game/port/vr-demo/README.md` and
`game/port/RESUME.md`. Overall goal remains original Godot Open Saber on PSVR;
this is the native stereo bring-up candidate, not that finished game.

## Historical 00.13 and subsequent scene-only checkpoint

**Then-new compiled/packaged candidate: 00.13**, in `builds/00.13/`, with matching
symbols, source snapshot and SHA-256 checksums. It records the native compositor
output-owner source milestone below; unused backend functions are still linker-
stripped and runtime VR is NOT activated. Runtime behavior stays on the existing
fallback/external-PCK path, with a 00.13 HUD/disabled-VR label. Backend UBSan tests,
native engine/SELF/layout checks, PKG validation/extraction and the actual packaged
fallback's host input/HUD test pass. User confirmed all requested 00.13 console
input/menu/close checks pass; no PSVR rendering test. Delivery status is
in `builds/00.13/UPLOAD_STATUS.json`: all 81,395,712 bytes were retrieved and
SHA-256 verified before publishing `/data/pkg/Godot-GPU-Diagnostic-00.13.pkg`
on `CONSOLE_IP:2121`. No selector/game changes or older-installer deletion.
00.11 and 00.12 package/source/symbol archives remain unchanged.

### Historical scene-only source — VR-demo scene and retryable HMD ownership

User requested the VR demo after confirming 00.13 works. New independent project:
`game/port/vr-demo/`, with XROrigin3D/XRCamera3D, stereo XR viewport, static depth
markers, once-only native-interface pose anchoring, tracking-loss blackout and
Cross/start, Circle/stop lifecycle. No guessed IPD/FoV, synthetic tracking or
MobileVR fallback. Shipped fallback and all release files are unchanged.

**This is not headset output yet:** the engine still has no registered PSVR XR
interface; the scene displays that explicit status and keeps XR off. Native
module startup, reversible output mode, calibrated XR views and synchronized GPU
eye-image transport are still required. No guessed mode-query ABI or unproven
frame-start-event texture reuse was introduced.

Native HMD cleanup now returns bool and retains state on failed close/terminate/
symbol lookup; reopen cannot lose a failed-close handle, and live state cannot be
overwritten by init/open. Rejects another owner's already-initialized service.
Expanded failure-injection tests and all existing backend/lease regressions pass.
Native Godot compile/link and ELF checks pass. New `tests/vr_demo_test.gd` passes
for source and exported development PCK with a test-only interface fixture that
skips rendering; this proves lifecycle logic, not stereo pixels or tracking.

Development PCK: `~/ps4-godot-port-research/native-output/PSVR-Demo.pck` (not sent
to PS4). No new version/installer/upload for an incomplete runtime path. Details,
test commands and remaining boundaries: `game/port/vr-demo/README.md` and
`game/port/RESUME.md`. Rebuild SELF before packaging the changed workspace ELF.

### Historical 00.12 release

**Previous compiled candidate: 00.12**, in `builds/00.12/`. Native Mesa build, complete
Godot engine link, SELF conversion, ELF/loader-layout checks, PKG validation and
extracted payload comparisons passed. Matching ELF symbols and platform source
snapshot are saved beside the package. All three `builds/00.11/SHA256SUMS.txt`
entries were rechecked **OK**; the confirmed baseline remains unchanged.

00.12 adds the render-thread-only shared VideoOut lease seam and builds all eight
imported PSVR hardware units plus the pinned RADV sampled-image descriptor bridge
as engine inputs. Reprojection rollback/ordered retryable cleanup and lease
ownership/failure tests pass under UBSan. The fallback HUD identifies 00.12 and
states that VR is not enabled. See `game/port/tests/PSVR.md` for regression commands
and `game/port/RESUME.md` for the current boundary.

**The shipped 00.12 build does not start PSVR. Unused backend functions are still
linker-stripped; HMD/camera/Move activation, synchronized stereo handoff and Godot
XR registration remain unimplemented. This is a PCK-loader/backend-integration
candidate, not working Godot VR or the original Open Saber release. At the user's
request, 00.12 was uploaded to `CONSOLE_IP:2121` as
`/data/pkg/Godot-GPU-Diagnostic-00.12.pkg`; all 81,395,712 bytes were read back and
SHA-256 verified before the temporary upload was renamed into place. Receipt:
`builds/00.12/UPLOAD_STATUS.json`. No selector, game files or older packages were
changed. The user subsequently installed 00.12: YOMI reached the fallback demo,
PS menu/return preserved rendering and controls, and closing caused no bugs or
crashes. This is a fallback/lifecycle pass, not external YOMI gameplay or VR proof.**

### 00.13 source milestone — native compositor output owner

Added `game/port/engine/ps4/psvr/compositor.cpp/.h` and its graphics-build input.
It calls the existing lease and native reprojection APIs, registers two separate
1080p tiled VR output buffers on the borrowed handle, and provides retryable
rollback/stop. It confirms a blank scanout and drains both ordinary and GPU-pending
flips before unregistering/unmapping/freeing display memory. Registration group
IDs are tracked separately from buffer indices. No second VideoOut is opened.

The prototype's HDMI mode switch does not save/restore the previous mode, and the
available SDK exposes no verified typed mode-snapshot ABI. The new owner therefore
rejects ordinary TV modes unchanged and only accepts already confirmed 1080p
89.91/119.88 Hz. Safe output-mode save/switch/restore is still needed before runtime
activation. Module loading, stereo texture/fence ownership and Godot XR are not
implemented. The new source is not automatically called by Godot and is NOT in the
preserved 00.12 package/source snapshot; it is saved in the new 00.13 snapshot.
Native Godot compile/link and the expanded UBSan/mock regressions pass. No console
test of the new owner; the 00.13 package does not activate it.

## 1. The short version

We went from an OpenOrbis native VR practice prototype to a **real Godot 4.3 runtime running on the PS4**, with native Vulkan graphics, physics, DualShock 4 input and external game-pack loading.

- **00.11 remains the preserved external-gameplay baseline.** The user also confirmed **00.12's fallback/menu-return/close regression passes**, with no close crash.
- **Squash the Creeps runs on PS4** through the external PCK loader. The user confirmed gameplay works.
- The earlier **OSAB00001 prototype** remains the source of working headset, camera, Move and reprojection code.
- We have started bringing that hardware code into the Godot port, not rewriting its tracking from scratch.
- **Godot PSVR rendering is not connected yet.** No VR-enabled Godot package has been released.
- **The original Open Saber game is preserved, but its complete native PS4/PSVR gameplay is not finished.**

This file supersedes older “00.11 close test pending” statements elsewhere. Older release instructions describe what was known when those releases were sent.

## 2. Goal and decisions

The final goal is the original Open Saber Godot game on a homebrewed **PS4, firmware 11.00**, using **PSVR1, the PS Camera, two Move controllers and custom songs**, built with **OpenOrbis in Termux**.

Source game:
https://github.com/leandrodreamer/BeepSaber/tree/godot-4-port

Preserved source revision: `64200ad3572b634ae57159e234e87b5e3e5d96eb`.
The project contains the original scenes, models, GDScript and gameplay; the source audit counted 88 scripts and 52 scenes.

Important scope decisions:

1. The first C++ practice game was useful for proving hardware access, but it is **not** a substitute for the original game.
2. We chose to port Godot itself so the original game's scene/script/physics structure can remain intact.
3. The native prototype contributes **hardware and calibration/reprojection work**, not its replacement gameplay or software-rendered lobby.
4. More-engine-version work was explored, but the user redirected priority back to **VR/Open Saber**. Godot 3 work is parked for now.

## 3. Where everything is

Main shared workspace:

`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/`

All relative paths below refer to this directory.

| Location | Contents |
| --- | --- |
| `game/` | Original Open Saber Godot project plus porting work. |
| `game/port/engine/ps4/` | The Godot/OpenOrbis platform overlay. |
| `game/port/engine/ps4/psvr/` | Newly imported native prototype hardware sources; not yet wired into a running Godot VR interface. |
| `game/port/engine/mesa/` | Platform-specific private Mesa bridge source. |
| `game/port/tests/` | Host tests, SDK/ELF/package checks and integration tests. |
| `game/port/demo-3d/` | The small Godot rendering/physics/input test and loader fallback. |
| `native-reference/` | Earlier working native prototype, title ID **OSAB00001**. Kept separate and intact. |
| `builds/00.03/` through `builds/00.13/` | Retained release history, checksums, receipts and available source/symbol snapshots. |
| `games/SquashTheCreeps/` | Editable Godot 4.3/Mobile project, exported PCK, attribution and tests/results. |
| `games/YOMI-Hustle-COMPATIBILITY.md` | Findings explaining why YOMI currently cannot run. |
| `README.md` | Workspace navigation. |
| `game/port/RESUME.md`, `game/port/STATUS.md` | Detailed historical engineering notes; read this newer checkpoint first. |

Compatibility links in Termux:

- `~/open-saber-godot-ps4` → `game/`.
- `~/open-saber-ps4` → `native-reference/`.

Private tooling/research remains under Termux home (`/data/data/com.termux/files/home`):

- `~/ps4-tools/OpenOrbis/PS4Toolchain/`: SDK, libraries and packaging/conversion tools.
- `~/ps4-godot-port-research/godot-4.3/`: native engine checkout/build.
- `~/ps4-godot-port-research/mesa-ps4/`: native Mesa/RADV source/builds.
- `~/ps4-godot-port-research/orbis-compat/`: corrected SDK headers and runtime compatibility code.
- `~/ps4-godot-port-research/native-output/`: native artifacts and bridge objects.
- `~/ps4-godot-port-research/console-check/`: **private raw console logs**.
- `~/ps4-godot-port-research/export/`: host-tested original-game packs/exports.
- `~/private-project-backups/`: retained pre-move backups.

Android shared storage is **noexec**: keep executable tools and native host test binaries in Termux home. Native Git has also had shared-storage path-resolution problems; do not delete backups or change global Git security settings to “fix” that.

## 4. Milestones and versions

| Stage/version | Achievement | Actual result/limitation |
| --- | --- | --- |
| Native prototype, **OSAB00001** | Reused ALVR-PS4 hardware work for native headset/Move tracking, camera integration, calibration and reprojection, plus a simple C++ practice game. | Working hardware reference; not the original Godot game, and not complete custom-song gameplay. |
| Original-game preparation | Preserved the actual project; added logging and host song/beatmap checks. | Host tests exercised original parsing, 180 notes, 33 obstacles and a Vorbis `.egg` stream. Not native full-game proof. |
| Termux/toolchain setup | Installed native ARM64 build tools, OpenOrbis SDK, native conversion tools and .NET packaging support; set up a Godot 4.3 ARM64 host editor under Debian/proot. | Builds are performed on the phone, targeting PS4 x86-64. |
| Engine/renderer bring-up | Implemented startup, filesystem paths, timing, audio-driver source, networking support, entropy, TLS destructor handling and native Vulkan display integration. Built Mesa/RADV for PS4. | Full engine eventually compiled and linked; console testing was still needed. |
| **00.01–00.02** | Initial Godot diagnostic packages and metadata correction. | Startup failed. Adding icons fixed the icon display, not the executable/runtime problem. |
| **00.03** | Corrected native loader layout, including BSS/TLS issues. | Kernel logs then identified missing Fios2 runtime module. |
| **00.04** | Included open `libSceFios2.prx`. | Fios2 loaded; logs exposed the second missing runtime, `libc.prx`. |
| **00.05** | Included both open SDK runtime modules. | First real Godot/Vulkan red cube and GPU pixel-readback pass on PS4. The diagnostic's intentional exit subsequently crashed. |
| **00.06–00.07** | Investigated process termination and logging permissions. | 00.07 sustained about 15 seconds/904 flips, then faulted on an exit syscall. Some early crash reporting could hang. Do not reuse these tests. |
| **00.08** | Autonomous Godot 3D scene: lighting, spinning cube, bouncing rigid body, camera and HUD. | User confirmed it worked well; logs showed 59–60 FPS through 50 seconds and 106 floor contacts. Closing still crashed. |
| **00.09** | Native DS4 input in the engine, with an interactive test scene. | User confirmed it worked. Closing was not yet fixed. |
| **00.10** | External PCK selection, per-pack userdata/logging, bundled fallback; prepared and uploaded Squash. | User confirmed **Squash the Creeps works on PS4**. YOMI fell back; closing still crashed. |
| **00.11** | Fixed the kernel-identified missing graphics suspend checkpoint and improved incompatible-pack messages. | Built, validated, uploaded and **user-confirmed to close without crashing**. Latest baseline to preserve. |
| Current VR source work | Imported prototype hardware into the Godot overlay; built/tested a native descriptor-export helper; hardened calibration handling. | Compile/test progress only. No new VR package, active Godot XR interface or headset image yet. |

## 5. The working build to keep

**Version:** 00.11  
**App:** Godot PS4 PCK Loader  
**Title ID:** `GDOT00001` — separate from prototype `OSAB00001`.

Local package:

`builds/00.11/Godot-GPU-Diagnostic-00.11.pkg`

SHA-256:

`ef4af3f04cbce6ae5f1616626ae3e9a07ddefa41164c71b66ae4254289463ca1`

Last verified PS4 upload:

`/data/pkg/Godot-GPU-Diagnostic-00.11.pkg`

Preserved debugging/recovery files:

- `builds/00.11/godot-00.11-symbols.elf.gz`
- `builds/00.11/port-source-00.11.tar.gz`
- `builds/00.11/SHA256SUMS.txt`
- `builds/00.11/UPLOAD_STATUS.json`

The source archive and symbols match the released build. **The current editable source has additional, unshipped VR work.** Do not overwrite the 00.11 archive/package with that work. The packager version is still 00.11: **bump it before producing any next release**.

User confirmation establishes that the reported menu-closing crash is fixed in their test. It does not establish every suspend/reconnect path, long-session stability or complete graceful in-game quit support.

## 6. What fixed the corruption and closing problems

### Startup / “application data is corrupted”

The failed packages were checked against the installed/uploaded bytes, so this was not simply a damaged USB or FTP copy.

Actual work included:

- Corrected OpenOrbis ELF/SELF conversion/layout issues, including preserving the BSS gap and using the required native TLS alignment.
- Kept the ordinary ELF symbol table required by conversion.
- Added package metadata/icons.
- Used kernel logs to discover missing startup runtime files.
- Packaged **both open SDK replacements**, `sce_module/libSceFios2.prx` and `sce_module/libc.prx`, as the SDK examples do.
- Added tests and extracted-package byte comparisons to prevent those omissions/layout regressions.

Do not replace those modules with copied proprietary game binaries or remove the validation checks.

### Closing / CE-34878-0

The decisive 00.10 kernel fault was:

`CPU_FAULT_SUBMITDONE_TIMEOUT_IN_SUSPEND_ASYNC`

with:

`submitDone() is not called`

Mesa already contained a correct per-present `sceGnmSubmitDone` checkpoint, **after its GPU wait**, but it was disabled by default. 00.11 requires `ORBIS_SUBMIT_DONE=1` **before Vulkan initialization**, and maintains the checkpoint in the parked exit loop.

This was not fixed by deleting resources, changing icons, suppressing messages or submitting the checkpoint after every command buffer. The user then confirmed 00.11 closed without crashing.

Separate limitation: raw/native-libc exit calls previously reached refused syscalls. Explicit game quit is still contained by parking/yielding for shell termination, rather than a fully implemented normal programmatic PS4 exit. Do not reintroduce timed `_exit` experiments.

## 7. Input, game loading and files on the PS4

Implemented DS4 support covers the initial user's controller: standard buttons, sticks, triggers, connection notifications, state release and bounded reopen retry. Rumble, motion/touch-coordinate input and multiplayer were not added. Individual edge/reconnect scenarios have not all been separately reported as tested.

External game selection:

- Put a trusted compatible exported PCK under `/data/godot-games/`.
- `/data/godot-games/launch.txt` contains its **relative** path, for example:
  `SquashTheCreeps/SquashTheCreeps.pck`
- Selection happens at startup through Godot `--main-pack`: the selected game gets its own project/settings/autoloads, not a scene loaded into the demo.
- Missing/invalid/incompatible selection falls back to the bundled DS4 demo. 00.11 displays the rejection reason.
- Change the selector only while the application is closed.
- Userdata is separated under `/data/godot-userdata/` according to the selected relative pack path. Changing that path also changes the selected userdata location.

Logs:

- Frontend boot: `/data/opensaber/godot/boot.log`.
- External game: `/data/godot-userdata/<relative pack path>/logs/godot.log`.
- New unshipped hardware logger destination: `/data/opensaber/godot/psvr-native.log`.

The last inspected/preserved selector pointed to `YOMI_Hustle/YourOnlyMoveIsHUSTLE.pck`; it was intentionally not changed by the 00.11 upload. **Inspect it on resume rather than assuming its current contents.**

There is no graphical picker, hot switching, console editor/importer or general native PC-extension/C# support. Header acceptance is not a promise that every Godot 4 export works. GDScript is not a sandbox: load only trusted packs.

## 8. Squash, YOMI and additional Godot versions

### Squash the Creeps — confirmed working

Prepared the official demo for **Godot 4.3/Mobile**, retained its gameplay, added left-stick movement bindings, and provided editable source, PCK, attribution and source pin.

Phone project: `games/SquashTheCreeps/project/project.godot`.

PCK: `games/SquashTheCreeps/SquashTheCreeps.pck`.

The project can be opened in the user's Godot 4.3 Android editor. It uses keyboard/gamepad controls; no touch-control overlay was added. Source/exported-pack tests exercised movement, jumping, spawning and loss UI, and the user confirmed native gameplay. Audio and save persistence were not comprehensively confirmed on hardware.

### Your Only Move Is HUSTLE — not supported yet

Inspection of the actual supplied PCK found:

- **Godot 3.5.1 / PCK format 1**, not Godot 4.3/PCK format 2.
- Required `tbfg` GDNative/NativeScript classes and a Windows/Linux library manifest.
- Supplied PC binaries are not PS4-native code.

Removing the version check will not convert its resources/scripts or native library. A compatible Godot 3 runtime/renderer **and** a PS4 port of the required native library/source are separate prerequisites. No claim is made that Steam files alone are sufficient. The supplied game files were not modified or redistributed.

### Additional-version investigation — parked

Acquired official Godot 3.5.1 source at revision `6fed1ffa313c6760fa88b368ae580378daaef0f0`.
Investigated the route:

`Godot 3 GLES → Mesa EGL → Zink → RADV/Vulkan → VideoOut`.

The separate native EGL/GLES/Zink dependency build **completed with exit 0** in `~/ps4-godot-port-research/mesa-ps4/build-orbis-gl/`. This did not replace the working Vulkan-only 4.3 build. No Godot 3 PS4 runtime or console-tested GL path has been produced. See `game/port/engine/GODOT3.md`; its older “build running” wording predates completion.

Priority is now VR/Open Saber, not further Godot 3 expansion.

## 9. Current VR work: exactly what has been done

The user specifically requested reusing **OSAB00001**. We are doing that.

Copied from `native-reference/src/` into `game/port/engine/ps4/psvr/`:

- `hmd.cpp/.h`: headset module/device bindings and reported optics.
- `tracker.cpp/.h`: HMD/per-eye/controller tracking and prediction.
- `camera.cpp/.h`: camera frame handling.
- `move.cpp/.h`, `hid.cpp/.h`: Move input, tracking integration, battery/haptics support.
- `hmd_setup.cpp/.h`: native setup dialog handling.
- `reproj.cpp/.h`: native stereo reprojection service bindings.
- `log.cpp/.h`: bounded native logging, adapted to a separate Godot log path.
- MIT license and `ORIGINAL_SHA256SUMS.txt`: provenance before integration edits.

The original reference folder was not rewritten. No practice-game/lobby replacement was copied into Godot gameplay.

### Checks completed on these sources

- All **eight hardware translation units** pass native PS4 SDK syntax compilation using the corrected Orbis ABI headers.
- Found and resolved a standalone SDK C++ `<cmath>` include issue by using the standard C math header for finite checks.
- Hardened the Godot copy of HMD opening: reject invalid/non-finite/zero/negative or numerically unusable device FoV instead of guessing prototype fallback optics.
- Rejected calibration closes the handle; failed close keeps it available for owner cleanup/retry.
- Host UBSan tests pass valid device FoV, invalid values, cleanup, reopen preservation and failed-close retry.
- Native logging now uses `/data/opensaber/godot/psvr-native.log`, not the prototype's `/data/opensaber/native.log`; initialization is guarded and directories are FTP-readable.

### GPU descriptor bridge completed as a building block

New files:

- `game/port/engine/ps4/psvr_image_descriptor.h`
- `game/port/engine/mesa/psvr_image_descriptor.c`
- `game/port/engine/build_psvr_descriptor.py`

They copy the **eight-dword native sampled-image descriptor** from a live view belonging to our pinned RADV driver. This prepares a path without CPU pixel readback; an opaque `VkImage` handle itself is not a native compositor texture descriptor.

The bridge rejects unsuitable formats/views, unbound/multisampled/disjoint images and unsupported compression. Failed validation leaves the caller's descriptor unchanged. It requires valid internal RADV handles, not arbitrary input.

Tests passed:

- Host UBSan descriptor-copy/format/rejection tests.
- Compile-command replacement/validation self-check.
- Real x86-64 PS4 object compilation against the actual pinned Mesa headers and compile configuration.

Native object: `~/ps4-godot-port-research/native-output/psvr_image_descriptor.o`.
Pinned Mesa revision: `1a59cc147b54e3970814b37313e2f27357672e9d`.

**Important boundary:** the copied hardware sources are not yet registered/initialized through a running Godot XR interface. The descriptor object is not yet a complete framebuffer handoff or synchronized VR presentation path. There is no new PSVR PKG and no verified Godot image in the headset.

## 10. Next steps when development resumes

1. **Keep 00.11 untouched.** Use its package/symbol/source snapshots for recovery; bump the version before packaging experimental VR work.
2. **Finish shared display ownership.** Mesa's existing swapchain owns VideoOut. The prototype's `screen_init()` opens its own output, so do not run both independently. Give the native reprojection path coordinated access to the existing output and safely register/release its VR buffers.
3. **Finish the stereo-image handoff.** Produce correct per-eye Godot textures/views, use the reviewed descriptor bridge, and establish GPU completion/lifetime ordering before the native compositor consumes them. A descriptor copy alone is not synchronization.
4. **Implement/register the native Godot XR interface.** Reuse the prototype's HMD, camera, Move and reprojection code. Feed Godot the system's actual eye poses/IPD/FoV and tracking confidence, with consistent units and origin/floor calibration. Do not guess lens geometry or replace tracked eye poses with device position.
5. **Verify a minimal real Godot VR scene.** Test stereo output, head/Move motion, controller actions, calibration, tracking loss/reacquisition, headset reconnection and PS-menu close. Retain the known-working SubmitDone policy, including appropriate wait paths.
6. **Connect the original Open Saber project.** Use its original scenes/models/scripts/physics, native controller actions and haptics, then verify menus, saber cuts, scoring and stable audio timing.
7. **Verify custom songs on hardware.** Reuse the original map loader and existing decoder; check filesystem access, supported upstream map formats, music playback, timing, persistence and useful errors. Do not promise every modern Beat Saber map format automatically.

Related unresolved platform work: native `getcwd`/shader-cache errors, broader filesystem/persistence validation, audio hardware/timing confirmation and proper programmatic exit. These are not erased by the successful PS-menu close test.

## 11. Tests and safe operating rules

Useful latest tests:

- `game/port/tests/psvr_descriptor_test.c`
- `game/port/tests/psvr_hmd_test.cpp`
- `game/port/engine/build_psvr_descriptor.py --self-test`
- Existing input, PCK/path/save, exit-loop, build-config, ELF/SELF-layout and package/runtime-module tests in `game/port/tests/`.

Distinguish host/mocked checks, native compilation, successful upload and actual console testing. They prove different things. Native compilation does not establish headset safety or working gameplay.

Standing delivery instructions:

- Keep every new release in the shared `builds/<version>/` folder **and** send its package to the PS4 when FTP is available.
- Last used server: `CONSOLE_IP:2121`; kernel-log server: TCP `3232`. Availability may change; do not claim a transfer without verification.
- Upload as `.part`, retrieve/hash-verify the bytes, then rename/publish. For game installation, publish the selector **last**.
- Remove only superseded remote diagnostic installer files after the replacement is verified. Preserve local history, installed apps, game packs and save data.
- Preserve an existing selector unless a change is explicitly part of the requested operation; back it up when replacing it.
- Keep raw kernel/system logs private. A short capture must have a time/size bound; verify process identity before stopping a saved PID.
- Do not re-run old 00.07 timed-exit tests or repeatedly reproduce crashes. Some early tests could hang crash reporting and require reboot/rejailbreak.
- Keep required runtime modules, entropy/TLS/error handling, license notices and calibration validation. Do not fake symbols or relax PCK version guards to make something appear supported.

**Resume point:** user requested this pause/checkpoint after the hardware sources and descriptor bridge compiled successfully. Next coding work is the shared-VideoOut and synchronized stereo handoff, not a new tracking implementation and not another replacement game.
