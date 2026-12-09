# 2 · PSVR head tracking

libSceHmd and libSceVrTracker drive the headset. This is the exact call order, the struct field offsets, the quality gates, and the places where a wrong order produces a silent black screen.

### 2.1 Detection and initialization order

`PSVRInterface::initialize()` (`port/engine/ps4/psvr/xr_interface_psvr.cpp:75`) runs exactly once,
in this order. Do not reorder: the tracker needs an open headset handle, and the compositor
needs the tracker's buffer sizes.

```cpp
log_init();
if (!godot_psvr_display_available()) {                 // Mesa must have drawn one TV frame
    print_error("PSVR: display lease unavailable; draw one TV frame before initializing PSVR.");
    return false;
}
int32_t user = -1;
const int user_rc = sceUserServiceGetInitialUser(&user);   // Orbis user service
if (user_rc != 0) return false;
load_module("libSceHmd",      0x80000022, hmd_module);      // internal module id
load_module("libSceVrTracker",0x80000023, tracker_module);
load_module("libSceCamera",   0x019a,     camera_module);   // public id
load_module("libSceVideoOut", 0,          videoout_module); // 0 = already loaded
hmd_init(hmd_module, &hmd);
hmd_open(user, &hmd);
tracker_start(tracker_module, camera_module, hmd.handle, &tracker);
tracker_run_thread();
psvr_compositor_start(hmd_module, videoout_module);
```

Module loading itself (`load_module`, same file, top): the path is built as
`/%s/common/lib/%s.sprx` where `%s` comes from `sceKernelGetFsSandboxRandomWord()`, then
`sceKernelLoadStartModule`. A wrong sysmodule id returns an error at load time; a **wrong
but loadable** id is worse — it loads, and every call fails later. Ids above are the ones
that work.

`0x80000022`/`0x80000023` are not in the public SDK headers; they were found by probing and
are the values in the shipped build.

### 2.2 The APIs, exactly

All resolved with `sceKernelDlsym(module, name, &fn)`; never linked directly.

| Function | Signature as used | Notes |
|---|---|---|
| `sceHmdInitialize` | `int(HmdInitializeParam*)` | `{void *reserved0; uint8_t reserved[8];}` zeroed. `rc < 0` → another owner has it; **never** call `sceHmdTerminate` in that case. |
| `sceHmdGetDeviceInformation` | `int(HmdDeviceInformation*)` | status, panel size, latency, HMU mount. |
| `sceHmdGetDeviceInformationByHandle` | `int(int handle, HmdDeviceInformation*)` | re-read on demand. |
| `sceHmdOpen` | `int(int userId, int type, int index, void *param)` → handle | call as `sceHmdOpen(user, 0, 0, nullptr)`; handle `> 0` is success. Invalid handle later returns `0x81110003`. |
| `sceHmdGetFieldOfView` | `int(int handle, HmdFieldOfView*)` | `{float tan_out, tan_in, tan_top, tan_bottom;}` |
| `sceHmdClose` | `int(int handle)` | |
| `sceHmdTerminate` | `int(void)` | only if we initialized it. |

Status values (`HMD_STATUS_*` in `hmd.h`): `0 READY`, `1 NOT_READY`, `2 NOT_DETECTED`,
`3 NOT_READY_HMU_DISCONNECT`. Only `READY` is usable; the engine treats everything else as
"no headset" and refuses to start VR.

`hmd_open` refuses to continue when the FoV tangents are not finite/positive — it closes the
handle instead of rendering with prototype optics (`hmd.cpp:104-119`). Do not "fix" that by
substituting constants.

### 2.3 Getting pose — the tracker

Structs (`port/engine/ps4/psvr/tracker.h`, all packed to the sizes below):

```cpp
struct TrackerPose {                 // 0x40 bytes
    float px, py, pz; uint32_t reserved0;
    float qx, qy, qz, qw; uint32_t reserved1[8];
};
struct GetResultParam {              // 0x38 bytes
    uint32_t size; int32_t handle; uint32_t result_type;
    uint64_t prediction_time; uint32_t orientation_type;
    /* reserved */ };
struct ResultData {                  // 16384-byte buffer, 16-byte aligned
    /* handle, connected, timestamps, recalibrate_necessity,
       status, position_quality, orientation_quality, led_color,
       velocity[3], acceleration[3], angular_velocity[3],
       angular_acceleration[3], camera_orientation[4] */
    TrackerPose device_pose;         // offset 0x80
    TrackerPose left_eye_pose;
    TrackerPose right_eye_pose;
    TrackerPose head_pose;
};
```

Constants: `RESULT_PREDICTED 0`, `RESULT_RAW 1`, `ORIENTATION_ABSOLUTE 0`; status
`1 TRACKING`; quality `0 NONE`, `3 NOT_VISIBLE`, `6 PARTIAL`, `9 FULL`.

Per-frame read (`tracker_update`, `port/engine/ps4/psvr/tracker.cpp:432`):

```cpp
GetResultParam gp{};
gp.size = sizeof(gp);
gp.handle = g_hmd_handle;
gp.result_type = RESULT_PREDICTED;
gp.orientation_type = ORIENTATION_ABSOLUTE;
p_get_time(&gp.prediction_time);              // sceVrTrackerGetTime — same clock as poses
memset(g_result_buf, 0, sizeof(g_result_buf)); // 16384 bytes
int rc = p_get_result(&gp, g_result_buf);
if (rc < 0) return;                            // keeps last good pose, marks stale later
const ResultData *r = (const ResultData *)g_result_buf;
```

The engine stores `status`, both qualities, `device_pose`, `left_eye_pose`, `right_eye_pose`,
`head_pose`, `timestamp`, and refreshes `last_seen_us` when position quality is 6 or 9.

### 2.4 Coordinate system, units, rotation, rate

- Units: **metres**. Positions are direct copies, no scaling: `pose_transform()` builds
  `Transform3D(Basis(Quaternion(qx,qy,qz,qw).normalized()), Vector3(px,py,pz))`.
- **No axis conversion is applied.** PSVR tracker space is used as Godot space directly
  (right-handed, Y-up, −Z forward). The evidence that this is correct is empirical: in the
  shipped game, looking up raises the view and walking forward moves the same way the world
  does; there is no dedicated axis-convention unit test.
- Rotation arrives as a quaternion `xyzw`; Godot `Quaternion(w,x,y,z)` constructor order is
  respected in code as `Quaternion(pose.qx, pose.qy, pose.qz, pose.qw)`.
- World scale / play-space: applied at the very end, in `scaled_pose()` —
  `pose.origin *= XRServer::world_scale; return XRServer::reference_frame * pose;`. So a
  game can move its `XROrigin3D` and everything follows.
- Update rate: the tracker thread consumes camera frames asynchronously (camera at its own
  fixed rate, ~60 Hz on PSVR) and the engine samples the **latest** result **once per
  rendered frame** in `XRInterface::process()`. There is no queue and no interpolation in
  our code; the SDK's predicted pose is timestamped and used for reprojection.
- Head pose is the **midpoint of the two eye poses**, not `head_pose`:
  `head_transform.origin = (eye0.origin + eye1.origin) * 0.5;` (`xr_interface_psvr.cpp:205`).
  Reason: the eye poses are what the projection is built from; the midpoint keeps the
  camera between them.

### 2.5 Loss, occlusion, recovery

`update_tracking()` (`xr_interface_psvr.cpp:180`) accepts a sample only when **all** hold:

```cpp
tracker.last_result_rc == 0 && tracker.status == 1 &&
(position_quality == 6 || position_quality == 9) &&
(orientation_quality == 6 || orientation_quality == 9) &&
sample_clock.fresh(tracker.timestamp, sceKernelGetProcessTime()) &&
pose_transform(device) && pose_transform(eye0) && pose_transform(eye1) &&
eye0.origin.distance_to(eye1.origin) > 0;
```

Otherwise the head tracker is invalidated (`head->invalidate_pose("default")`) — the last
display pose is *not* silently reused as "tracked". `sample_clock.fresh()` allows exactly
**250 000 µs** (250 ms) from arrival of a new timestamp; zero timestamp means "no sample".

Recovery is automatic: the thread keeps running, and the next valid sample re-publishes the
pose. Device-level recovery lives in `tracker_register_device`/`tracker_unregister_device`
with a **2 s** retry (`RETRY_US`), used when a Move or the HMD drops off the bus.

Recalibration exists (`sceVrTrackerRecalibrate`, `tracker_recalibrate_all()`,
`tracker.cpp:784-815`) but **has no caller in the engine** — see §8. If the user re-centres
from the PS menu and the scene is off, that is currently handled by the game's own height
offset, not by a recalibration call.

---

---

Next: [PS Move tracking](03-ps-move-tracking.md)
