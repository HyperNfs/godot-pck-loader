# Faithful Open Saber PS4 port — current status

**Latest checkpoint (2026-10-24): native Godot4.3/Vulkan, DS4 and external
Squash work; the user now confirms 00.11 closes without crashing. Development
is paused. Native prototype hardware import and descriptor bridge compile/tests
pass, but no Godot VR package/interface is ready. YOMI remains unsupported.
Read [../../history/PROGRESS_SUMMARY.md](../../docs/history/PROGRESS_SUMMARY.md) for the complete
current milestone/resume record. Older sections below retain historical state;
“00.11 close test pending” no longer describes the latest user confirmation.
This is not yet a completed Open Saber VR port.**

The goal is the original Godot game running on PS4 with PSVR, two Moves and its
custom-song support. Do not substitute the earlier native practice game, and do
not package this PCK with that game's executable: that executable cannot run
Godot scenes or GDScript.

## Latest candidate — 00.11 frame checkpoint/close correction; uploaded

The00.10kernel fault is CPU_FAULT_SUBMITDONE_TIMEOUT_IN_SUSPEND_ASYNC, with
`submitDone() is not called`, not merely generic CE-34878-0. Enable Mesa's
existing ORBIS_SUBMIT_DONE per-present path before Vulkan creation; keep native
checkpoints running in the parked exit loop too. No per-submit calls or force
exit. Tests/link/SELF/package/extraction and fallback HUD test pass. Uploaded
and SHA256 verified; selector and Steam files unchanged. Console verification
of PS-menu suspend/close is still needed. See port/RESUME.md and builds/00.11.

YOMI's actual pack is Godot3.5.1/PCK1, with required tbfg NativeScript classes
and Windows/Linux GDNative library manifest. Current Godot4cannot run it by
ignoring the header. Need Godot3runtime plus PS4 native library port/source;
see games/YOMI-Hustle-COMPATIBILITY.md.00.11only improves the visible reason.

## Previous release — 00.10 external PCK loader; Squash console-confirmed

User confirmed00.09controls work and requested external resource packs.00.10
now reads /data/godot-games/launch.txt and passes a validated selected pack to
stock Godot's startup `--main-pack`: its own project, settings, scene and autoloads,
not a scene loaded into the demo. Separate per-pack user:// directories preserve
existing saves; native forced game logging records errors in that directory.
Fallback to the embedded DS4 demo for absent/invalid selector/header/data folder.
Only trusted, unencrypted Godot4.3 PCKs are recommended. No graphical picker,
hot switching, native extensions or C# runtime was added. Header checks do NOT
fully validate a pack/project and cannot promise every game works.

Native link/SELF/loader/package checks pass; extracted SELF/PCK/runtime bytes
match. Host UBSan covers path/header/bounds/fallback/save handling and actual
Squash PCK; isolated gameplay smoke passes (two retained resources at teardown).
See workspace builds/00.10/README.txt and port/RESUME.md for exact paths/checksum.
After user requested upload, FTP reconnected:00.10PKG, Squash PCK/credits and
selector all uploaded and RETR/SHA256 verified. Selector was published last.
Removed only older remote00.09diagnostic installer; local history remains.
Receipt: workspace builds/00.10/UPLOAD_STATUS.json. User subsequently confirmed
native Squash works; menu closing still faults.00.11is its correction candidate.

## Console-confirmed input baseline — 00.09

Prepared the official Squash the Creeps project for Godot 4.3/Mobile, with the
editable project and 1.7 MiB PCK in workspace `games/SquashTheCreeps/`. Source
and isolated-pack tests exercise the original gameplay. User confirmed it runs
on PS4 in00.10; close stability, audio and saves are not fully verified.
See its README for phone import, controls, attribution and source cleanup warning.

00.09 adds initial-user DS4 support to the actual Godot platform, not just the
scene: standard button/axis mapping, connection notification, state release,
and retry. The 3D scene now demonstrates sticks, triggers and button events.
Native engine build, SELF/ELF checks, package validation/extraction, host axis
checks and isolated demo-event tests pass. User then confirmed00.09works;
reconnect/audio/individual edge checks were not separately reported.
No rumble/multiplayer/VR or external-pack picker is added. Closing is NOT fixed.

Shared: `../builds/00.09/Godot-GPU-Diagnostic-00.09.pkg` relative to `game/`.
SHA-256: `df42dcf3e04b5da5e12ba72a6d76ab4c39863cd4c1f185a1c196b712c839b36b`.
After the user re-enabled FTP, upload to CONSOLE_IP:2121 succeeded and the
remote bytes were SHA-256 verified. PS4: `/data/pkg/Godot-GPU-Diagnostic-00.09.pkg`.
Removed only the older 00.08 diagnostic installer after verification; local
history/installed games unchanged. `builds/00.09/UPLOAD_STATUS.json` records it.
User confirmed controls, then requested the00.10PCK loader above.
Keep lifecycle/getcwd issues open; save isolation is implemented but not yet
verified on console. See `port/RESUME.md`.

## Latest console result — 00.08 runs; closing crashes

User confirms the3D demo runs well. Retrieved logs show59–60FPS through50s
and106floor contacts, but the user reports a crash on shell/menu close. The
latest boot entry has no Shutdown marker. Klog has coredump progress, not the
initiating fault, so don't claim the old timed-exit SIGSYS was identified here.
See workspace `builds/00.08/CONSOLE_RESULT.md`. Lifecycle handling is next;
keep00.08 as a rendering baseline, not a stable app. Older notes below predate
this result. No new experimental build has been sent for this fault.

## Current workspace and rendering baseline 00.08

All user-facing files are now under
`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/`: `game/`,
`native-reference/` and `builds/`. Home source links and native platform source
links resolve correctly. The packager follows the current workspace location.
See `port/RESUME.md` for the current checkpoint; older sections retain history.

User authorized a small 3D demo: 00.08 is BUILT and validated locally, with a
lit floor/spinning cube, physics ball, orbit camera and FPS/time/contact HUD.
Host physics/scene/animation checks pass; the user has now confirmed native
lighting/UI/physics works well, and logs record 59–60 FPS. The complete ELF/SELF were properly relinked/converted and the
extracted package/runtime hashes verified. Shared PKG:
`../builds/00.08/Godot-GPU-Diagnostic-00.08.pkg` relative to `game/`.
FTP upload to CONSOLE_IP:2121 now SUCCEEDED and was SHA-256 verified by RETR.
Remote: `/data/pkg/Godot-GPU-Diagnostic-00.08.pkg`. Removed only the older
00.07 diagnostic PKG after verification. User subsequently confirmed 00.08 works
well except for the closing crash; see the current result above.

00.07 can hang crash reporting, requiring reboot/rejailbreak. Do not relaunch
it. 00.08 has NO automatic quit and contains failed `_exit` calls by logging
and sleeping instead of invoking either refused exit API. Host mocks/UBSan
pass, but this is NOT normal shutdown support or a guarantee against another
console hang. Managed lifecycle and getcwd/directory fixes remain necessary.

## Historical hardware run: 00.07 (GPU sustained PASS; shutdown unsuccessful)

- CONSOLE RETEST: installed 00.07 passes GPU/timing, keeps the cube visible,
  presents 904 frames and ends with zero tracked BO/sync/context/VA resources.
  Boot log reaches `Shutdown, exit=0`. Fatal SIGSYS follows in libkernel,
  now called from native libc (branch source `0x8000905d8`). The exit hook
  resolved native libc successfully but that path ultimately hits the same
  refused exit. Do not claim normal shutdown fixed or a render-time crash.
- FTP permission fix works: boot.log and logs/gpu-diagnostic.log retrieved.
  The latter confirms the separate getcwd/shader-cache errors still present.
  Private evidence: `console-check/klog-confirmed-gpu-pass-exit-sigsys-00.07.txt`,
  `boot-00.07.log`, `gpu-00.07.log`.
- Recommended progression: stable interactive 3D/physics/input/audio/filesystem
  and proper app lifecycle; then minimal calibrated native PSVR/Move scene;
  then integrate the original Open Saber scenes/gameplay/custom songs. Original
  assets can be used in smoke tests early; do not replace its game logic.
- 00.05 klog: Godot 4.3, Vulkan 1.3.359 Mobile on PlayStation 4 Liverpool,
  native VideoOut initialized; `PASS: PS4 native timing and Vulkan 3D
  draw/readback`. Four flips and zero tracked driver resources at teardown.
  User independently saw the gray background and red cube.
- Crash followed the test's intentional quit: SIGSYS 12. Branch PC `0x2e68020`
  minus image base `0x400000` identifies `_exit@plt` at `0x2a68020`. Native
  `process_ps4.cpp` now interposes `_exit`, retaining SDK exit handlers and
  resolving native libc `_Exit` instead of the refused libkernel syscall.
  Resolution errors are logged, then wait for shell termination, not a hot loop.
- Host tests cover status preservation, bounded names/count, module lookup and
  API failures. Cross-build, source/converted ELF checks and SELF conversion
  pass. An ELF guard rejects the old unsafe dynamic `_exit` import.
- The cube now remains visible 15 seconds before testing normal shutdown.
  Diagnostics root is set to 0755 so FTP (different UID) can read boot logs.
- Packaging automatically exports the canonical test before building. 00.06
  was superseded before handoff after its old instant-quit PCK was detected.
  00.07 has the exact fresh PCK, SHA-256
  `0bac55903b83fa84f38a260838aaf5c8c8da79da29a2b42e2e79325c3beca3e8`.
- Package validation/extraction and remote read-back pass. Final PKG SHA-256:
  `5dce8ad78330cd1e8076aeb9e3c97a747b70b9ab444ce202a49c8f678bb6aa95`.
  PS4: `/data/pkg/Godot-GPU-Diagnostic-00.07.pkg`.
  Shared: `/storage/emulated/0/projects/OpenSaberPS4-builds/00.07/`.
  Older remote diagnostic PKGs removed only after verified replacement.
- Kernel capture refreshed, latest PID 1612. See private `console-check/`
  status/PID files; capture ends at 15 minutes/16 MiB. Saved 00.05 evidence:
  `klog-confirmed-gpu-pass-exit-sigsys-00.05.txt`. Verify 00.07, not backlog.
- Known separate failure: native `getcwd` is unsupported, causing POSIX
  directory errors and no shader cache. Filesystem persistence, full original
  game, audio timing and PSVR/Move still need work and hardware verification.

## Previous build: 00.05 (GPU PASS, then shutdown SIGSYS)

- Klog independently confirms installed 00.04, successful Fios2 loading, then:
  `Loading /app0/sce_module/libc.prx fails (0x80020002)` and
  `exception: 0xa0020102 (PRX_SCE_MODULE_LOAD_ERROR)`.
- 00.05 now packages both `libSceFios2.prx` and `libc.prx`, matching the COMPLETE
  runtime set of all 17 SDK sample module folders. Both are open SDK shims.
  No proprietary runtime download and no executable change.
- `stage_runtime()` tests verify exact copies and failure if either SDK source
  is absent. GP4 manifest assertion requires both. Full package validation and
  extraction confirm SELF, PCK and both modules match staged inputs.
- Uploaded/read-back SHA-256:
  `319eb15e3145a1b3d6c15764b2c1df95fe50786e0fe3944b1d646f5c3cb2e29f`.
  PS4: `/data/pkg/Godot-GPU-Diagnostic-00.05.pkg`.
  Shared: `/storage/emulated/0/projects/OpenSaberPS4-builds/00.05/`.
- USER RULE: future uploads go to `/data/pkg` and old diagnostic PKG files
  are removed AFTER the new upload is verified. Removed only old 00.02/00.04
  diagnostic packages from `/data/pkg` and `/data/opensaber/install`. Actual
  deleted paths are in 00.05 `UPLOAD_STATUS.json`. No installed apps, unrelated
  packages, save data or local build history were deleted.
- New bounded kernel capture PID 22405; verify current PID file if resuming.
  Saved 00.04 evidence is private `console-check/klog-confirmed-libc-00.04.txt`.
  New capture is `klog-launch-live.txt`, may start with backlog, and expires
  after 15 minutes/16 MiB. Only treat a new 00.05 launch as the retest.
- Retest succeeded through boot and GPU readback, then crashed at shutdown.
  Current state and exit fix are documented above.

## Previous build: 00.04 (Fios2 loaded; libc shim missing)

- User enabled FTP 2121 and GoldHEN klog 3232 at CONSOLE_IP. Retrieved installed
  SFO independently confirmed 00.03. Live klog captured its actual failure:
  `Loading /app0/sce_module/libSceFios2.prx fails (0x80020002)` followed by
  `exception: 0xa0020102 (PRX_SCE_MODULE_LOAD_ERROR)`.
- The process spawned, then native module startup terminated it before our
  logger. This explains the missing Godot log folder; the icon was not the cause.
- Packaging omitted a standard OpenOrbis runtime file. 00.04 now includes
  `sdk/src/modules/libSceFios2.prx` at `sce_module/libSceFios2.prx`, just like SDK
  samples. This is the SDK's open-source shim, not a downloaded Sony binary.
  The SDK license is already in the package. Manifest assertion prevents omission.
- SELF and PCK are byte-identical to 00.03, isolating the runtime-file fix.
  Package validation passes. Extracted SELF/PCK/module exactly match inputs.
  SDK shim SHA-256:
  `3f8236c5996cf8e9917b8d27706d9743f6603d89de3b9859eacbb9f466b19c01`.
- Shared: `/storage/emulated/0/projects/OpenSaberPS4-builds/00.04/`.
  PS4: `/data/opensaber/install/Godot-GPU-Diagnostic-00.04.pkg`.
  Upload was retrieved and hash-verified, then renamed from `.part`.
  PKG SHA-256:
  `820c4c810ba77a4013509d52b030daf43dcab24961537f3f365c38c5cf74b472`.
- User has been asked to install 00.04 and launch. A fresh read-only bounded
  klog capture is active for up to 15 minutes/16 MiB, latest PID 17614. See
  private `~/ps4-godot-port-research/console-check/klog-capture-status.txt` and
  `klog-launch-live.txt`. Backlog includes 00.03 failures; verify the new version.
  Saved evidence: `klog-confirmed-fios2-00.03.txt`. Keep raw system logs private.
- No successful Godot/GPU boot yet. Nothing was remotely installed/deleted.

## Previous build: 00.03 (failed console launch)

- User confirmed 00.02 still fails although the icon now loads. Icons were not
  sufficient to fix launch. No Godot log directory appears.
- Found a reproducible `create-fself` bug: it added BSS size to file-backed
  data size but omitted the alignment gap before BSS. For this engine the
  converted RW memory ended at `0x59d7d78`, 20 bytes before BSS ended at
  `0x59d7d8c`. Fixed the converter to use the actual BSS end address.
- Four Go regression cases pass, including the alignment-gap case that failed
  before the fix. Source patch/test are in `port/engine/patches/`. The fixed
  converter is installed in the private SDK; original retained as
  `create-fself.pre-bss-fix`.
- The linker formerly used 16-byte TLS alignment but the converter rewrote it
  to 32 after thread offsets were linked. Linker TLS now explicitly uses 32.
  Relinking succeeded in 32.90 seconds. Linked ELF, converted ELF and wrapped
  SELF now agree exactly on entry, RW memory end and all TLS header fields.
- `check_ps4_elf.py` now checks converted images and BSS containment as well.
  `check_ps4_loader_layout.py` rejects the old converted image and old wrapped
  SELF; the new chain passes. Packaging now runs these checks automatically.
- 00.03 package validation and shared-copy hashing pass. SHA-256:
  `9055b618f63be196cb69eb758ef93f08e1936d9fab14ae0e8253d027e1c2b936`.
  Local: `/storage/emulated/0/projects/OpenSaberPS4-builds/00.03/`.
  Native: `~/ps4-godot-port-research/native-output/gpu-diagnostic-00.03/`.
- User requests all future builds on PS4 AND under the projects folder.
  Packaging automatically creates the shared copy. 00.03 upload was blocked
  at the time by No route to host; user installed it manually. Connectivity
  has since been restored, and 00.04 is uploaded and hash-verified.
- These fix genuine format inconsistencies, NOT a proven diagnosis of the
  console rejection. If the corrected package still fails, obtain loader/klog
  output before guessing more changes. FTP and console retest require the user.

## Historical console test and project move

- Connected successfully to the requested PS4 FTP server. Installed
  `/user/app/GDOT00001/app.pkg` matched the original local 00.01 PKG exactly:
  SHA-256 `f767512062cd61c45638f0df92096f526b8ac3c28a774be9d43f854476cbca37`.
  This rules out a damaged USB copy; it does not prove a valid executable.
- `/data/opensaber` contained only the older prototype's `native.log`.
  No Godot log directory existed. The diagnostic's appmeta directory was empty;
  the working prototype had icon assets. Missing package icons were confirmed,
  but are not yet proven to be the reason for the launcher rejection.
- `package_diagnostic.py` now packages both icons and checks their dimensions
  and presence in package metadata. 00.02 kept the SELF unchanged to isolate
  this packaging fix. It validated, and extracted SELF/PCK/icons matched inputs;
  the user subsequently confirmed it still failed to launch.
- New PKG SHA-256:
  `72a1b15ef96a67c5020f5e13c958b16b327b3ec8478f1e5f78966db41739755f`.
  Uploaded to `/data/opensaber/install/Godot-GPU-Diagnostic-00.02.pkg` and
  downloaded back to verify its hash. Nothing was installed/deleted remotely.
- Both project trees moved to `/storage/emulated/0/projects`, with every copied
  file hash-checked. Old home paths are compatibility symlinks. Private backups
  remain in `~/ps4-godot-port-research/private-project-backups`. Build tools,
  the native engine workspace and executable host tests stay private because
  Android shared storage is noexec. Post-move config, packaging and prototype
  host tests passed. Do not execute the old `build/*-test` copies from shared
  storage; `make test` now builds/runs its current binaries in a private cache.
- Native Git cannot currently resolve the shared-storage path (`Invalid path
  '/storage/emulated': No such file or directory`). The private pre-move Git
  repository is usable and retained. No global trust settings were changed.
  Source reads, Python tests and compiler access to the moved code passed;
  the attempted shared-storage `git diff --check` did not pass.

## Original project

- Source: https://github.com/leandrodreamer/BeepSaber/tree/godot-4-port
- Revision: `64200ad3572b634ae57159e234e87b5e3e5d96eb`.
- Working tree: `/storage/emulated/0/projects/open-saber-godot-ps4`;
  `~/open-saber-godot-ps4` remains a compatibility symlink.
- Preserves the complete upstream checkout, including its 88 original scripts,
  52 scenes, original model/material/shader assets, map parser and audio files.
- The physics runtime must remain Godot's implementation. Game logic has not
  been rewritten in C++; no assets have been replaced with practice geometry.
- Upstream calls this branch work in progress. Preserving it does not imply all
  its existing features were complete or correct before this port.

## Changes so far

1. `project.godot`: enable file logging at `user://logs/opensaber.log`, with
   `max_log_files=3`. Also enable desktop S3TC/BPTC texture imports alongside
   existing mobile formats. Without that import setting a desktop PCK export
   omitted required texture variants and failed to start.
2. `OQ_Toolkit/vr_autoload.gd`: use its existing logger to record engine version,
   OS, display backend and resolved log location at VR initialization.
3. `game/BeepSaberMainMenu.gd`: bind an empty argument when the no-argument
   `focus_exited` signal calls the existing one-argument keyboard handler.
   This fixes a reproduced upstream startup/shutdown signal error without
   changing the handler or the keyboard's text-entered signal.
4. `game/BeepSaber_Game.tscn`: set the missing BeatSage-to-YouTube UI NodePath.
   This fixes a reproduced upstream `Node not found: ""` error.
5. `game/scripts/HighscoreTable/HighscoreTableTest.gd`: update the old Dictionary
   fixtures to the existing MapInfo API and free the test nodes. Production
   high-score logic is unchanged.
6. `port/tests`: add actual Godot integration tests for logging and the original
   song/beatmap parser in the exported resource pack.
7. `port/engine/ps4`: begin the actual Godot/OpenOrbis platform, including
   startup/file paths, boot logging, native mixer output, native entropy,
   networking setup and a real pthread-based libc++ TLS destructor hook.
   This remains engine bring-up, not a validated graphical/VR export target.
8. `port/engine/ps4/display_server_ps4.*`: add the real Vulkan/VideoOut display
   adapter using the separately compiled Orbis Mesa fork. Its object compiles;
   the complete graphics-enabled engine now links with corrected SDK headers.
9. `port/engine/RENDERER_RESEARCH.md`: document the selected WSI implementation
   and the unresolved shared-VideoOut ownership required for PSVR reprojection.
10. `port/engine/patches`: save the native static-Volk loader patch and the small
    Android-host compatibility-check fix. Add a hardware-only native timing and
    3D draw/readback test, without changing the original game's main scene.

The logging test captures stdout, warnings and messages from the existing VR
logger. This is engine/application logging, **not** a native PS4 crash handler
or a pre-engine boot logger. File rotation limits file count, not the bytes in
one running session. The PS4 OS backend implements a writable user path, but
that mapping remains console-unvalidated. Host log paths are not PS4 paths.

## Tests performed in Termux

Official Godot `4.3.stable.official.77dcf97d8`, Linux ARM64 binary, runs inside
`proot-distro` Debian. This is a host test environment, not the console engine.

- Complete project import: exit 0, no GDScript parse/compile errors after the
  fixture repair. The dummy renderer still reports mesh/viewport diagnostics.
- All six existing high-score tests passed using isolated test user data.
- Resource export through the existing `Windows Desktop` preset: exit 0, no
  GDScript parse/compile errors. This is only a convenient existing desktop
  resource-export configuration, not a Windows executable or a PS4 preset.
- Exported PCK starts its original main scene in headless mode for 120 frames,
  with the source tree **not mounted**: exit 0, no missing-resource, missing-node,
  signal-arity or script errors found. Dummy renderer diagnostics and existing
  shutdown resource-leak diagnostics remain. This is not a clean visual or VR
  test, and not proof of complete gameplay.
- Logging self-test from the isolated PCK: passed.
- Song self-test from the isolated PCK: passed. Calls the original map parser,
  verifies 180 notes and 33 obstacles from the bundled chart, reads the original
  `.egg` Vorbis stream with a positive duration, and verifies original game and
  saber scene resources exist. Does not test hardware audio output or cuts.
- Cross-build: the initial headless engine compilation reached linking and
  failed. Its networking/TLS fixes were superseded by the corrected ABI overlay
  and a full graphics-enabled build. That build was paused on request, then
  resumed and completed with exit 0 in 1:03:30.34. Follow-up incremental links
  included native timing, preserved symbols and optional weak-hook fixes.
- Final ELF validation and OpenOrbis SELF conversion passed. ELF: 92,101,312
  bytes; three aligned load segments, executable entry and native TLS.
- `GDOT00001` GPU diagnostic PKG built (about 78 MiB) and passed all packager
  validation checks. Extracted SELF and PCK match their originals byte for byte.
  This is a diagnostic application, not an Open Saber replacement.
- Native Mesa Vulkan driver compiled; its native executable link probe passed
  (26,665,320-byte ELF). No console execution is claimed.
- Godot's PS4 Vulkan/VideoOut display adapter object cross-compiled successfully.
- Static Volk loader host contract test passed: actual ICD dispatch path,
  Vulkan-version fallback, cleanup and reinitialization (mock ICD, no GPU).
- `port/tests/ps4_runtime_test.gd` parses and exits 77 on the host, correctly
  skipping hardware-only timing/rendering checks. It has not passed on console.
- SDK syntax checks pass for the native audio, entropy, TLS and now-enabled
  POSIX socket sources. Host checks pass for build configuration, entropy
  chunking/failure handling and TLS destructor ordering/reentrancy on four
  worker threads plus main-thread shutdown. These are not console tests.

Artifacts and reports are under `~/ps4-godot-port-research`:

- `export/OpenSaber-current.pck` — refreshed full original-game resource pack;
  isolated song/logging tests and 120-frame host startup pass as described above.
  A PCK alone is not an installable PS4 game.
- `native-output/gpu-diagnostic-00.07/IV0000-GDOT00001_00-GODOTPS4GPU00001.pkg`
  — current shutdown retest, **not the finished game**. Earlier folders remain
  locally for comparison. 00.01–00.04 failed startup; 00.05 passed GPU then
  crashed on exit; 00.06 was superseded before handoff.
- `export-pack.log`, `packed-game-launch.log`, `highscore-tests.log`.
- `logging-pck-test.log`, `song-pck-test.log`, `patched-import.log`.
- `godot-host/Godot_v4.3-stable_linux.arm64` — host test binary.
- `godot-4.3` — engine source, now with an experimental PS4 runtime-bring-up
  platform linked from `port/engine/ps4`. See `port/engine/README.md` for its
  precise status; graphics integration is experimental and PSVR is unfinished.

Example isolated-PCK test command from Termux:

```sh
proot-distro login debian \
  --bind "$HOME/ps4-godot-port-research:/work" -- \
  /usr/bin/env XDG_DATA_HOME=/tmp/opensaber-pck-song-test \
  GODOT_SILENCE_ROOT_WARNING=1 \
  /work/godot-host/Godot_v4.3-stable_linux.arm64 \
  --headless --xr-mode off --main-pack /work/export/OpenSaber.pck \
  --script res://port/tests/song_pack_test.gd
```

Replace the final script with `res://port/tests/logging_test.gd` for logging.
Tests deliberately disable XR; they do not simulate successful PSVR support.

## Console-side work still required

Stock Godot 4.3 has no PS4 platform implementation, and no compatible working
Godot 4/OpenOrbis export target was found in this investigation. An experimental
platform has now been started in `port/engine/ps4`: its entry point, OS and POSIX
objects cross-compiled, and the complete initial headless engine compile reached
linking. The corrected full native Vulkan engine now links, passes ELF checks
and converts to a SELF. The build has completed; no background compiler is
needed. Artifacts are in `~/ps4-godot-port-research/native-output/`.
The refreshed original-game PCK passes its isolated host tests, but existing
forced-shutdown resource/RID leaks remain. Native XR is not implemented and
no successful console boot has been observed; 00.01 was rejected by the launcher.
OpenOrbis alone does not provide those remaining integrations.

1. **Godot OS/platform backend:** OpenOrbis cross-build, startup/linking,
   threads, files, networking, writable user directory, timing, native startup
   logs/crash diagnostics, and package/export integration.
2. **GPU/display backend:** validate a usable Godot rendering path on PS4,
   including shaders, imported textures, render targets, stereo rendering and
   presentation/reprojection to PSVR. ALVR's software lobby renderer is not a
   Godot renderer and cannot render this game's models/materials unchanged.
3. **XR backend:** register a Godot XR interface/trackers, connect headset and
   two Move poses/buttons/haptics, projection/eye transforms and lifecycle.
   Reuse only the needed ALVR device/tracking portions and retain their MIT
   notices; do not import its PC streaming application as the game runtime.
4. **Audio backend:** the initial native driver now connects the Godot mixer
   to SceAudioOut in source and passes SDK compilation checks. Verify real
   hardware output, shutdown and stable song/render timing. Keep Godot's
   existing Vorbis decoder and original song logic, not a replacement engine.
5. **Hardware acceptance:** original menus, models, shaders, physics and cutting;
   a complete bundled song; custom songs; persistence; tracking interruption;
   sustained frame timing and audio synchronization on PS4 11.00.

These are implementation requirements, not completed features. Do not create a
new installable PKG claiming the full game until that runtime actually works.

## Renderer leads inspected, not validated for Godot

- https://github.com/PS4-OpenGNM/vulkan-ps4
  revision `f4d940b723771b3fe637e8ac0704bb5d6ab19622`.
  Its source explicitly reports `multiview = VK_FALSE`; it is not established
  as a drop-in backend for Godot's stereo Vulkan path.
- https://github.com/orbis-ports/mesa-ps4
  revision `1a59cc147b54e3970814b37313e2f27357672e9d`.
  Selected experimental backend, with actual native WSI surface/swapchain code.
  Driver build and executable link probe passed; Godot hardware output and
  PSVR multiview/reprojection are not yet verified.
- https://github.com/iHaiDeeZ/DolphinPS4
  local revision `69360a158a9619d7c877d4229c2b37b0a34982dc`.
  Contains experimental PS4 Mesa/RADV support and custom build/SDK glue. The
  existence of this emulator port is not proof of Godot/PSVR compatibility.
  The local checkout is `~/ps4-godot-port-research/dolphin-ps4`.

## Working prototype retained, not used as the port

`~/open-saber-ps4` and the delivered v0.1 PKG are unchanged. The user confirmed
that build's tracking works on PS4 11.00. It is a useful hardware reference,
**not** the requested complete game and not the basis for a gameplay rewrite.

Prototype PKG SHA-256:
`da44ff3452f027a3159aa641a918b5e29c95ffe8d17ea7abd914c225477aa212`.
