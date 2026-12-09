# 7 · Verification and evidence

What was actually run, on which build, and what the log lines look like when it works versus when it fails. Every row names the artifact it came from.

| Claim | Status | Proof |
|---|---|---|
| Headset opens, FoV read, status READY | **works, console** | `hmd.cpp:77-120`; log line `sceHmdGetFieldOfView -> 0x0` in OpenSaber logs |
| Head 6-DoF pose drives the camera | **works, console** | `xr_interface_psvr.cpp:180-221`; user-confirmed gameplay 01.14 at 50–60 FPS |
| Head *position* accuracy | **partial** | position quality reaches `FULL`, eye separation > 0; no ruler/scale test was performed |
| Stereo eyes from calibrated frusta | **works, console** | `get_projection_for_view`, `uv[]`; both eyes render in shipped builds |
| Supersampled submit + native reprojection | **works, console** | `compositor.cpp`, `post_draw_viewport`; timing log `PSVR timing: readback=… us` |
| PS Move open/read/buttons | **works, console** | `move.cpp`; user-confirmed sabers track in 01.14 |
| Left/right Move identity | **works, with limitation** | SDK slot order only (`shortcut:` comment) |
| Trigger + face buttons | **works** | `set_input` names above; HUD in `examples/godot-psvr-starter` reads `trigger` |
| Haptics / rumble | **never implemented** | no `sceMoveSetVibration` call exists |
| PS4 Camera body/skeleton tracking | **not implemented** | camera is used only as the tracker's frame source (`camera.cpp`) |
| Recalibration on PS-menu return | **implemented, unused** | `tracker_recalibrate_all()` has no caller |
| Headset setup dialog | **implemented, unused** | `hmd_setup.cpp` wraps `sceHmdSetupDialog`; nothing calls it |
| Loader can run a VR PCK | **engine-side verified** | installed 00.16 eboot contains `PS4 native HMD reprojection`; a VR PCK through it has not been run on the console yet |
| the external project starter scene | **host-verified, not console-run** | `tools/check-starter.sh`: headless rig test + PCK export + header guard pass |
| Move slot swap when held crossed | **not tested** | no reassignment path exists |

Explicit unknowns, do not guess around them:

- Why camera config **type 5** never reaches `TRACKING` while type **4** does. Type 5 was
  accepted by every API and silently produced no poses.
- The meaning of the calibration bits we pass (`pad_position=1`, `move_position=1`,
  `hmd` manual). They work; their exact semantics are undocumented.
- Whether `head_pose` differs from the eye midpoint in a way that matters. We use the
  midpoint and never validated the alternative.
- Positional drift/latency numbers per session. No measurement exists.
- Whether Move rumble is reachable at all through `libSceMove` on this firmware.

---

## Appendix B — error codes seen in practice

| Code | Where | Meaning |
|---|---|---|
| `0x81110003` | `sceHmd*` | invalid/stale headset handle (headset unplugged or closed) |
| `0x81260811` | `sceVrTrackerGpuSubmit` | camera frame already being processed — sleep 1 ms and resend |
| `0x80ee0002` | `sceMoveInit` | already initialised by someone else: borrow it, never terminate |
| `0x80aa001a` | unrelated (Cordial loader) | not part of this stack; ignore if it appears in old logs |

---

Next: [Limitations](08-limitations.md)
