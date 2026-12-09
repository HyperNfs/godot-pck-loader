# 9 · Reusing this repo for another port

Three things in here are reusable independently. Pick the layer you need instead of forking
everything.

## 9.1 Run a different game on the same loader

Nothing to build. The loader is game-agnostic:

```sh
python3 tools/install_pck.py --pck ./MyGame.pck --name MyGame --apply
```

Requirements: Godot **4.0–4.3**, PCK **v2**, unencrypted, **Vulkan** renderer (Mobile or
Forward+). Then launch `GDOT00001`. This is the cheapest way to test whether a project is
portable at all — no packaging, no signing, seconds per iteration.

## 9.2 Ship your own standalone app

Add one name and two defines; everything else is a copy of the loader recipe.

1. `port/engine/ps4/detect.py` — add the app name to the `ps4_app` allowlist.
2. `port/engine/ps4/SCsub` — `CPPDEFINES` for that app (title, whether the bundled PCK is used).
3. `port/engine/ps4/godot_ps4.cpp` — pick the boot path: bundled PCK vs `launch.txt`.
4. `port/engine/package_diagnostic.py` (copy) — change `TITLE_ID`, `CONTENT_ID`, title, icon.
5. Build with `ps4_app=yourapp`, export your PCK, package, install.

Keep the `--paid 0x3800000000000011 --sdkver 0x05508001` FSELF flags and the
`ATTRIBUTE=0x04004000` SFO flag, or the console shows "corrupted data".

## 9.3 Port a different engine version

The platform layer is small and the drift is measurable, which is what makes this a diff
rather than a fork. Before starting, diff the four interfaces that carry the port:

| Interface | File in the engine | What to look for |
|---|---|---|
| Rendering context | `drivers/vulkan/rendering_context_driver_vulkan.h` | new pure virtuals (4.7 added HDR surface calls) |
| XR interface | `servers/xr/xr_interface.h` | `post_draw_viewport` return type, namespace moves |
| Pack format | `core/io/file_access_pack.h` | `PACK_FORMAT_VERSION` (4.3 writes v2, 4.7 writes v4) |
| Display server | `servers/display_server.h` | enum namespaces (`DisplayServer::VSyncMode` → `DisplayServerEnums::…`) |

If `PACK_FORMAT_VERSION` moved, the loader guard must move with it **and** the engine must be
rebuilt — a pack from a newer engine will not load into an older one no matter what the guard
allows, because `project.binary`, scene and script formats moved too.

## 9.4 Port a different game framework or non-Godot app

The reusable part is the pattern, not the code:

- **One external project directory, one selector file, one user directory per project.** That
  triple is what makes iterating over FTP safe: nothing is overwritten that you cannot name.
- **Validate the container header before uploading**, using the same rules the native side
  enforces, so a bad export fails on the phone instead of on the console.
- **Separate bootstrap log from engine log.** The bootstrap log tells you whether the app
  picked your content at all; the engine log tells you what the content did.
- **Write the native marker string into the binary** (`PS4 native HMD reprojection`) and grep
  the packaged eboot for it. That is how you prove which build is installed without trusting
  filenames.

## 9.5 What is not reusable

- The exact struct layouts in [head](02-psvr-head-tracking.md) and [Move](03-ps-move-tracking.md)
  docs are firmware-visible ABI for libSceHmd/libSceVrTracker/libSceCamera. They do not change
  between ports; they change (rarely) between firmware versions. Assert the sizes at startup.
- The stereo constants (1152×1296, `refresh_rate=13`) belong to PSVR hardware, not to this repo.
- The `xs`/`PSVR` interface name is a choice made by this engine's XR driver. Any game ported to
  it must look for `PSVR`, not `OpenXR`.

---

Back to [README](../README.md)
