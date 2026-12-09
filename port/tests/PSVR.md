# PSVR bring-up checks (native backend and stereo-demo source)

Run in `GodotPCKLoader/port` using Termux Clang. Outputs live in Termux storage because
Android shared storage is not executable. These are mock/CPU tests, not hardware
or Godot XR acceptance tests. The Mesa checkout must have the shared-display
patch and copied includes described in `engine/README.md`.

```sh
MESA="$HOME/ps4-godot-port-research/mesa-ps4"
VULKAN="$HOME/ps4-godot-port-research/godot-4.3/thirdparty/vulkan/include"

clang -std=c11 -D_GNU_SOURCE -D__PS4__ -Wall -Wextra -Werror \
  -Wno-unused-parameter -fsanitize=undefined -fno-sanitize-recover=all \
  -Itests/mock-psvr-wsi -I"$MESA/src/vulkan/wsi" \
  tests/psvr_display_test.c -o "$HOME/psvr-display-test"
"$HOME/psvr-display-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-compositor \
  tests/psvr_compositor_test.cpp \
  -o "$HOME/psvr-compositor-test"
"$HOME/psvr-compositor-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-reproj \
  tests/psvr_reproj_test.cpp -o "$HOME/psvr-reproj-test"
"$HOME/psvr-reproj-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-hmd \
  tests/psvr_hmd_test.cpp engine/ps4/psvr/hmd.cpp -o "$HOME/psvr-hmd-test"
"$HOME/psvr-hmd-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-compositor \
  tests/psvr_tracker_test.cpp engine/ps4/psvr/camera.cpp -o "$HOME/psvr-tracker-test"
"$HOME/psvr-tracker-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-compositor \
  tests/psvr_move_test.cpp -o "$HOME/psvr-move-test"
"$HOME/psvr-move-test"

clang -std=c11 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-radv -I"$VULKAN" \
  tests/psvr_descriptor_test.c engine/mesa/psvr_image_descriptor.c \
  -o "$HOME/psvr-descriptor-test"
"$HOME/psvr-descriptor-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all tests/psvr_sample_clock_test.cpp -o "$HOME/psvr-sample-clock-test"
"$HOME/psvr-sample-clock-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-ip-ps4 \
  tests/ps4_resolver_test.cpp -o "$HOME/ps4-resolver-test"
"$HOME/ps4-resolver-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all -Itests/mock-psvr-readback \
  tests/psvr_stereo_readback_test.cpp -o "$HOME/psvr-stereo-readback-test"
"$HOME/psvr-stereo-readback-test"

clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=all tests/profile_ps4_test.cpp -o "$HOME/ps4-profile-test"
"$HOME/ps4-profile-test"
python tests/test_psvr_hold_pose.py
python tests/test_ps4_splash.py

python engine/build_psvr_descriptor.py --self-test
python tests/test_ps4_build_config.py
python tests/test_diagnostic_packaging.py
```

The stereo-readback test includes the actual `psvr/stereo_readback.h` helper. It
checks byte-identical eye/row/colour order, one fenced atlas read, reuse and format
changes, failure fallback draining before free, no per-frame failed-allocation
retries, reinitialization and invalid input/short reads. The atlas deliberately
omits CPU_READ: Godot maps CPU_READ textures without fencing queued GPU copies.
This mock verifies call order/layout, NOT RADV GPU transfers or measured PS4 FPS.
Runtime timing logs report readback/native-copy averages after 120 frames and then
every 1200, while retaining the 4 MiB native log cap. No Godot core change is needed.

The WSI test includes the actual patched `wsi_orbis.c`, not a second implementation
of the lease. The unused-parameter exception is for an existing Mesa diagnostic
function. Coverage: invalid/missing owner, GPU timeout, flip-status error/timeout,
unchanged failure outputs, duplicate acquisition, swapchain recreation refusal,
wrong-owner release, TV flip suppression while preserving SubmitDone, compositor
flip counts not pinning TV images, failed-stop ownership retention, resumed TV
presentation, multiple scanouts and teardown retries.

A permanently failing stop deliberately prevents destruction of display/device
memory and retries until shell termination. The test injects two failures then
success; it cannot prove that shell close or native module cleanup works on PS4.
The lease transfers the VideoOut handle only, not swapchain or stereo textures.

The compositor-owner test compiles the real `psvr/compositor.cpp`. It checks
invalid modules/indices, rejection of TV modes without the mode module, both known
VR rates, default-request switch/restore and failure retries, borrowing the existing
handle, blanking before TV images can be reused,
tiled/VR output attributes, registration-group versus buffer-index handling,
startup failure at each SDK stage, and retryable cleanup failures. Both ordinary
and GPU-pending flips must drain and a blank scanout must be confirmed before
unregistering/freeing output memory. It also checks WSI-triggered cleanup and that
retrying a physical-memory release does not unmap twice. SDK/reprojection/lease
calls are mocked here; separate tests above cover the real reprojection and WSI
implementations. Streaming cases check unchanged RGBA/BGRA copies with GPU channel selectors,
blackout, separate slots,
busy-slot drops, SDK retirement and failed-submission ownership. The reprojection
test checks label alignment/idle validation, publication and failure retention.
No test proves hardware behavior or actual output-mode transitions.

The HMD test now also covers rejection of another owner's initialization, live
state/repeated-open guards, failed reopen-close preserving the old handle, and
retryable close/terminate/symbol-resolution failures. `hmd_stop` returns `bool`;
false means keep the module loaded and retain pending state for another stop.

The tracker/camera test compiles the real tracker implementation and camera owner.
SDK calls and thread creation/join are mocked. It checks partial camera startup,
video-sync rejection, camera stop/close retention, missing camera, memory-query/
alignment/allocation/map/init/register failures, duplicate starts, failed thread
creation/join, missing shutdown symbols, unregister/terminate failures, and unmap/
release retries without a second unmap. Tracker allocations now retain physical
handles/sizes for release; the stop signal is atomic. These checks do NOT establish
native tracker/reprojection GPU completion. In 00.14, the registered PSVR interface
starts these services only when a project calls initialize (the separate VR demo
does so; the TV fallback does not).

The sample-clock test covers startup advance, independent clock epochs, stale
samples, reconnect/zero timestamps and application clock rollback. It does not
establish SDK sample quality, eye poses or headset comfort.

The Move tracking/input test compiles the real `move.cpp`; its SDK/tracker boundary
is mocked. It checks absent/sleeping controllers, stable slots, delayed opens,
connect/disconnect/reconnect, registration retries, independent sample epochs,
stale samples, NONE/NOT_VISIBLE/unknown quality, NaN/zero rotations, result errors,
exclusive ownership, and retryable unregister/close/term. No HID, vibration, manual
LED, battery or streaming symbol is allowed. The real tracker test also covers
controller limits, priority eviction with failed unregister, duplicate registration,
time/result failures and shutdown retaining registered controllers until successful
unregister. Input cases cover held/released buttons, independent stale input samples,
invalid trigger range and disconnect release. Tracker tests check the default
8333 us controller prediction lead, zero lead and the 16667 us maximum clamp;
head prediction remains zero. Compositor tests check 960x1080 eye data, the larger
allocation and non-overlapping SDK retirement labels. These checks do not prove physical Move tracking or hand assignment.

## Godot stereo-demo lifecycle checks

The independent `vr-demo/` project uses actual Godot XR APIs, but the test's native
interface substitute skips rendering. These checks do NOT prove eye pixels, GPU
completion, native-service safety or hardware tracking. The fixture stays outside
the exported resource tree. A mock success is not a PSVR acceptance result.

From Termux (the official ARM64 Godot host runs inside Debian):

```sh
WORK="$HOME/ps4-godot-port-research"
PORT=/storage/emulated/0/projects/godotstuff/GodotPCKLoader/port
proot-distro login debian --bind "$WORK:/work" --bind "$PORT:/port" -- \
  /work/godot-host/Godot_v4.3-stable_linux.arm64 --headless \
  --path /port/vr-demo --script /port/tests/vr_demo_test.gd --quit-after 180 \
  > "$WORK/vr-demo-test.log" 2>&1
grep 'VR_DEMO_TEST PASS' "$WORK/vr-demo-test.log"
! grep -q 'SCRIPT ERROR' "$WORK/vr-demo-test.log"
```

After exporting the development PCK as described in `vr-demo/README.md`, repeat
with `--main-pack /work/native-output/PSVR-Demo.pck` instead of `--path` to test the
actual exported scene. Logs: `~/ps4-godot-port-research/vr-demo-packed-test.log`.
Coverage: missing interface, rejected mono capability/view count, failed/partial
startup, own and other busy sessions left untouched, stereo viewport enablement,
initial interface-pose anchor, no world following or re-anchor, tracking blackouts,
failed-stop retention and retry, input dispatch and scene-exit cleanup ordering.
Headless dummy-renderer null-mesh diagnostics are expected in this host setup.
