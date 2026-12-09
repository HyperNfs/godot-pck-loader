# 1 · Porting the Godot 4.3 engine to PS4

The platform layer that turns a pinned Godot 4.3-stable checkout into a PS4 executable: which files exist, how they hook into the engine, and the three core patches that cannot be expressed as a platform plugin.

### 1.1 The two projects

| What | Path | Role |
|---|---|---|
| Godot 4.3 engine + PS4 platform | `/data/data/com.termux/files/home/ps4-godot-port-research/godot-4.3` | The actual engine source that is compiled. `platform/ps4/` + `platform/ps4/psvr/`. |
| Engine mirror used for packaging | `/storage/emulated/0/projects/godotstuff/GodotPCKLoader/port/engine` | Same files, byte-identical, plus `package_diagnostic.py`, `mesa/`, `licenses/`. |
| Mesa PS4 Vulkan ICD | `/data/data/com.termux/files/home/ps4-godot-port-research/mesa-ps4` (`build-orbis/src/amd/vulkan/libvulkan_radeon.a`) | Provides Vulkan on GNM and the VideoOut display lease used by VR. |
| Orbis compat layer | `/data/data/com.termux/files/home/ps4-godot-port-research/orbis-compat` | POSIX/libc shims the engine needs on Orbis. |
| PCK loader app | `/storage/emulated/0/projects/godotstuff/GodotPCKLoader` | TITLE `GDOT00001`, loads a Godot 4.x PCK from `/data/godot-games`. |
| OpenSaber Plus game | `/storage/emulated/0/projects/godotstuff/OpenSaberPlusPS4` | The shipped game (`OSAB00001`), its PCK export/packaging flow and its Godot-side VR glue. |
| OpenSaber (older) | `/storage/emulated/0/projects/godotstuff/OpenSaberPS4` | `OSAB00001` 01.12 line, same VR glue, older. |
| Toolchain | `/data/data/com.termux/files/home/ps4-tools/OpenOrbis/PS4Toolchain` | OpenOrbis SDK (`clang` target `x86_64-pc-freebsd12-elf`). |

Original game, engine version, and how the port works: Open Saber Plus is a fan-made Beat
Saber-like Godot 4 game. It is **not** a Unity/PS4 rebuild — the game ships as a Godot
**PCK** produced by a stock Godot 4.3 host build, and a **forked Godot 4.3 engine** with a
`ps4` platform (`Vulkan` via Mesa/RADV, `sceVideoOut` scanout, PSVR XR interface) runs that
PCK on Orbis. There is no Sony SDK, no Unity, no Proton: the platform layer is ours.

### 1.2 Files that matter (in this repository)

```
port/engine/ps4/psvr/hmd.{h,cpp}                 headset init/open/FoV/close             (64/168 lines)
port/engine/ps4/psvr/tracker.{h,cpp}             libSceVrTracker: memory, init, devices,
                                        per-frame result read, recalibration   (113/817 lines)
port/engine/ps4/psvr/move.{h,cpp}                libSceMove open/read/buttons            (172 lines)
port/engine/ps4/psvr/camera.{h,cpp}              libSceCamera open/config/start          (134 lines)
port/engine/ps4/psvr/hmd_setup.{h,cpp}           sceHmdSetupDialog (not called by engine)
port/engine/ps4/psvr/compositor.{h,cpp}          eye buffers, VideoOut mode, submit      (279 lines)
port/engine/ps4/psvr/reproj.{h,cpp}              sceHmdReprojection* wrappers            (375 lines)
port/engine/ps4/psvr/stereo_readback.h           GPU atlas -> one CPU copy per frame
port/engine/ps4/psvr/xr_interface_psvr.{h,cpp}   Godot XRInterface: trackers, projection,
                                        view transform, post-draw submit        (385 lines)
port/engine/ps4/psvr/sample_clock.h              250 ms freshness gate
port/engine/ps4/psvr/log.{h,cpp}                 local log, 4 MiB cap, also stdout
port/engine/ps4/godot_ps4.cpp           engine bootstrap, PCK selection, user dir
port/engine/ps4/pack_ps4.cpp            launch.txt + PCK header validation
port/engine/ps4/display_server_ps4.cpp  Vulkan headless surface + RD compositor
port/engine/ps4/os_ps4.cpp              OS layer (user id, dirs, env)
port/engine/ps4/SCsub, detect.py        build integration (ps4_app switch)
port/engine/mesa/psvr_display.{h,inc} VideoOut hand-off from Mesa WSI to the engine
port/engine/mesa/psvr_image_descriptor.c  Mesa image descriptor for PSVR eyes
port/engine/package_diagnostic.py  loader packager (GDOT00001)
port/engine/package_opensaber.py   game packager (OSAB00001)
port/engine/opensaber_boot.gd      the first-frame gate, game side
```

`port/engine/ps4/psvr/LICENSE.txt` is the MIT licence of
the PSVR platform code; keep it with any redistribution.

### 1.3 Engine modifications, beyond a stock Godot 4.3

1. New platform `platform/ps4/` (SCsub, detect.py, OS, display server, audio, net, joypad,
   process, TLS, PCK bootstrap, `link.x`).
2. `platform/ps4/psvr/` — the VR stack described in §2–§4.
3. Mesa patch: `psvr_display.h/.inc` + `psvr_image_descriptor.c` — the WSI hands the
   VideoOut handle and first buffer index to the engine instead of the engine opening a
   second scanout.
4. A PS4 core patch so `DirAccess` keeps working (`getcwd`/`chdir` symbols): packaging
   aborts if `getcwd`/`chdir` were compiled out (`package_opensaber.py` checks
   `dir_access_unix.ps4.template_debug.x86_64.o`).
5. No changes to Godot's Vulkan renderer or XRServer; PSVR is an `XRInterface` plugin.

### 1.4 Godot-side VR glue (game, reusable)

`port/engine/opensaber_boot.gd` waits for the first TV frame before loading the game
scene, and `OpenSaberPlusPS4/game/BeepSaber_Game.gd` picks the interface by name. The
minimal version of both is in `examples/godot-psvr-starter/`.

---

---

Next: [PSVR head tracking](02-psvr-head-tracking.md) · [PCK loader](05-pck-loader.md)


## Appendix — struct sizes to assert when porting

```
HmdDeviceInformation        0x20
TrackerPose                 0x40
GetResultParam              0x38
ResultData buffer           16384 (16-aligned)
Tracker InitParam           0x80
GpuSubmitParam              0x288
ReprojPose                  0x38
ReprojStereoParam           0x80
MoveData                    0x40
```

If an SDK header disagrees with these, **trust the header and re-derive the offsets**; these
numbers were verified against the OpenOrbis headers used to build the shipped binary.
