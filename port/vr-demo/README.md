# PSVR + PS Move tracking demo — 00.16 hand-position PCK fix

The user confirmed headset/PS Move tracking in 00.16 and subsequently confirmed
the hand-position hotfix is perfect. The original report concerned visual model
placement (HANDPOSITIONGUIDE.png), not a calibration failure. Active-service menu/close,
reconnect and latency acceptance are not established by that report.

PCK-only fix: both 16-cm blocks now have local centre Z=+0.08 m instead of -0.08 m.
They extend from the tracked point along local +Z over the handle, rather than
projecting forward along -Z. This offset rotates with the controller. Native poses,
head tracking, hand assignment and engine 00.16 are unchanged. No physical grip
calibration or guessed global head/camera offset was added. Visual fit is user
confirmed; the guide does not supply a measured model-to-tracker transform.

Use `../../builds/00.16-hand-position/PSVR-Demo-00.16-hand-position.pck` with
the already-installed 00.16 engine; no engine reinstall is required.

Two `XRController3D` markers now show measured Move translation and orientation.
SDK slot 0 is `left_hand` (red marker), slot 1 is `right_hand` (blue marker); this
is slot order, not automatic physical handedness or a hardware LED-colour match.
Hold/swap the controllers accordingly. The markers are orientation indicators,
not calibrated sabers or grip/aim offsets. Their default poses use the same
native tracker space as the headset, with no head-relative placement.

ALVR-PS4 reference: `nicolas-riera/ALVR-PS4`, commit
`3889e303b9365422397c6570f0fde27aabf4b25f`, MIT `client/src/move.cpp`/`.h`.
The existing MIT notice is retained in `engine/ps4/psvr/LICENSE.txt`. Only the
tracking path is integrated: Move discovery/state, VR-tracker registration,
poses/quality and reconnect. No network/video/audio, raw HID/battery polling,
rumble, manual sphere LED control, buttons, grip offsets or latency prediction.
The tracker itself owns the sphere lights. This is not an ALVR streaming client.

Asleep/absent controllers may connect later. Invalid/stale samples, camera loss
(NONE/NOT_VISIBLE quality) or disconnection hide the relevant marker instead of
claiming a frozen pose is tracked. Reconnection requires advancing samples.
Missing Move services leave working headset VR active. Shutdown unregisters before
closing handles; failures retain ownership for retry. Modules stay resident.

This separate Godot 4.3 project exercises the native **PSVR** XR interface added
in engine 00.14. It is not Open Saber or a replacement game. Three stationary,
unshaded boxes sit at different depths: red left, green centre, blue right.
No locomotion, animation, controller gameplay, guessed IPD or guessed FoV.

Startup waits for the first completed TV draw: Godot creates the real Vulkan
swapchain lazily, so `_ready()` is too early to borrow its display. Circle/exit
cancels a pending start. Engine 00.16 retains the 00.15 fix that initializes the bounded native log at
`/data/opensaber/godot/psvr-native.log` before SDK calls and records module/user
lookup return codes. Its SFO advertises/requires PSVR (`ATTRIBUTE=0x04004000`),
matching the working native prototype; PSVR must be connected for shell launch.

The scene uses `XROrigin3D`, `XRCamera3D`, XR shaders and `Viewport.use_xr`.
It rejects mono/busy sessions and enables stereo only after native initialization.
At the first valid tracked pose, the markers are anchored once relative to the
head and stay fixed in that space. Tracking loss hides the scene against black;
recovery does not re-anchor it. The HUD is hidden while VR is active.

**Cross/Enter:** start/retry. **Circle/Escape:** stop VR and return to TV.
No timed exit. An existing XR session is never taken over. Failed native shutdown
retains ownership/viewport for retry rather than releasing in-use resources.

## Native path and limits

Install the matching 00.16 engine package before selecting this PCK. 00.15 works
for the headset but does not publish Move poses. 00.14 failed
native startup on console and lacked the VR shell flags; do not use it for this
test. 00.13 and
earlier correctly report that the native PSVR interface is not registered.
Connect/power PSVR and the PS Camera. Native setup must obtain real calibrated eye
poses; missing/invalid/stale tracking produces black, not synthetic tracking.

The native path borrows Mesa's existing VideoOut and switches to 119.88 Hz VR,
restoring its known initial Any/default mode request and verifying the previous
resolution/rate on stop. CPU readback copies two 512x512 eye images into native
label-retired slots; this is a correctness-first bring-up path, not a performance
claim or zero-copy implementation. Frame-end SubmitDone remains for shell events.
See `../engine/README.md` for ownership/completion details.

Build, backend mocks and scene lifecycle tests pass. **No active-PSVR console
acceptance result yet.** First verify stationary stereo markers, head rotation and
translation, tracking-loss blackout, Circle/TV restore, then PS-menu return and
Close Application once. Stop immediately if the view is unstable or uncomfortable;
do not repeatedly reproduce a hang. Capture only bounded/private native logs.

## Tests and export

See `../tests/PSVR.md`. The host's `XRInterfaceExtension` fixture skips rendering;
it tests scene lifecycle only and is outside the exported resource tree.

```sh
# In Debian proot: bind this project at /port/vr-demo and research at /work.
/work/godot-host/Godot_v4.3-stable_linux.arm64 --headless --editor \
  --path /port/vr-demo --import --quit
/work/godot-host/Godot_v4.3-stable_linux.arm64 --headless \
  --path /port/vr-demo --export-pack 'Resource pack' /work/native-output/PSVR-Demo.pck
```

Original 00.16 release remains at `../../builds/00.16/PSVR-Demo-00.16.pck`.
Hand-position fix: `../../builds/00.16-hand-position/PSVR-Demo-00.16-hand-position.pck`.
The ordinary engine fallback remains TV-only. Preserve 00.11/00.12/00.13 releases
and the previous external-PCK selector when arranging a test launch.
