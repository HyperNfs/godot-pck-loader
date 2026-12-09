# Porting a Godot VR game to PS4 — handoff

Scope: how to take a **Godot 4.3 VR project** and make it run on the jailbroken PS4 with
our own Godot build (`GodotPCKLoader/port/engine/ps4`) plus the PSVR head/Move backend.
This is the same path Open Saber shipped on. Everything below was read from this tree,
not from memory; file references are exact.

Two routes. Start with A — it needs no engine rebuild and no new PKG.

---

## Route A — run your game as a PCK in the existing loader (fastest)

App: `GDOT00001` (`IV0000-GDOT00001_00-GODOTPS4GPU00001`), already installed on the console.

1. **Export from Godot 4.3**, "Export PCK/ZIP", **unencrypted**. The loader accepts PCK v2
   only, Godot major 4 and minor ≤ 3 (`port/engine/ps4/pack_ps4.cpp:112-131`).
2. **Copy to the console** over anonymous GoldHEN FTP `CONSOLE_IP:2121`:
   ```
   /data/godot-games/<Name>/<Name>.pck
   ```
3. **Point the loader at it** — `/data/godot-games/launch.txt` contains exactly one relative
   line, no leading `/`, `.pck` suffix required, no `\` or `:` characters, ≤ 1024 bytes:
   ```
   <Name>/<Name>.pck
   ```
   Components `.` and `..` are rejected (`pack_ps4.cpp:56-82`).
4. **Launch GDOT00001.** Success is visible in `/data/opensaber/godot/boot.log`:
   ```
   PCK: External project selected (fresh startup; separate userdata); path=/data/godot-games/<Name>/<Name>.pck; userdata=/data/godot-userdata/<Name>/<Name>.pck
   ```
5. **Per-game saves** land in `/data/godot-userdata/<Name>/<Name>.pck/`; the Godot log is
   `<userdata>/logs/godot.log`. Games cannot see each other's `user://`.

If anything in `launch.txt` or the PCK header fails validation, the loader **silently falls
back to its bundled demo** and reports the reason through `GODOT_PS4_PACK_STATUS` (HUD) and
`boot.log`. "It booted the wrong thing" almost always means a bad `launch.txt` line or an
encrypted / 4.4+ export — `pack_ps4.cpp:101-134` spells out each rejection message.

---

## Route B — your game as its own TITLE_ID app (like Open Saber, `OSAB00001`)

1. Put the project next to the engine (copy `OpenSaberPS4/` layout) and build the platform
   with `ps4_app=<yours>` for a `PS4_STANDALONE_GAME` binary. That define switches the
   bootstrap to bundle the game and skip `launch.txt` entirely:
   `user_dir=/data/opensaber/game`, log `/data/opensaber/godot/opensaber-boot.log`
   (`port/engine/ps4/godot_ps4.cpp:46-62`).
   Engine source: `~/ps4-godot-port-research/godot-4.3`, platform `port/engine/ps4`.
   Build details live in `port/engine/README.md`; rebuild with `ps4_app=loader` before
   packaging loader releases — each packager rejects the other app's bootstrap.
2. Package with a copy of `port/engine/package_diagnostic.py` and change only:
   `VERSION`, `CONTENT_ID` (`IV0000-<TITLE_ID>_00-<16 chars>`), `TITLE`, `TITLE_ID`.
   Keep `ATTRIBUTE = 0x04004000` — bit 14 marks PSVR support, bit 26 *requires* PSVR, which
   is what you want for a VR-only title.
   It also enforces `assets/icon0.png` = 512×512 and `assets/save_data.png` = 228×128
   (`package_diagnostic.py:49-50`) and stages `libSceFios2.prx` + `libc.prx` from
   `$SDK/src/modules` — both are mandatory, the app will not start without them.
3. Upload the PKG to `/data/pkg`, install, launch. A PKG that installs but shows
   **"corrupted data"** at launch means the SELF was built without `--paid`/`--sdkver`
   (lesson from the Horizon stage: `create-fself --paid 0x3800000000000011 --sdkver 0x05508001`).

---

## Game-side rules (these decide whether it works at all)

| Rule | Why |
|---|---|
| XR interface is named **`PSVR`**, not `OpenXR` | `PSVRInterface::get_name()`; an OpenXR-only project finds no interface and renders flat |
| Use generic XR nodes (`XRCamera3D`, `XRController3D`, `XRServer`) and pick the interface at runtime | same project then works in the editor (OpenXR) and on console (PSVR) |
| `PSVRInterface::initialize()` requires **Vulkan**, **single render thread**, and `xr/shaders/enabled = true` | `ps4/psvr/xr_interface_psvr.cpp:73-80`; otherwise it prints "PSVR requires Vulkan, enabled XR shaders and the single render-thread path." and stays inactive |
| Renderer must be **Forward+/Mobile Vulkan** — no Compatibility/GL | the backend reads Vulkan images via `psvr/stereo_readback.h` |
| **PS Move only**: left/right `TRACKER_CONTROLLER`, pose + trigger only — **no buttons, no haptics, no action sets** | design grab as proximity/grip, not a click |
| No GDExtension, GDNative, .NET, Steam API, encrypted PCK, 32-bit | not built into this engine |

Runtime interface selection (autoload, before your first XR scene):

```gdscript
func _ready() -> void:
    var iface := "OpenXR"
    if not XRServer.find_interface(iface):
        iface = "PSVR"            # console
        if not XRServer.find_interface(iface):
            push_error("No XR interface")
            return
    get_viewport().use_xr = true
```

Eyes render at 960×1080 (1152×1296 supersampled), then PSVR compositor + native
reprojection, so your scene should target roughly 1080p-per-eye budgets, not 4K.

**Hands:** PS Move reports a tracked pose, so a hand mesh parented to `XRController3D` is
enough. Reuse the confirmed 00.16 fix: a 0.16 m block whose mesh centre sits at **+0.08 m
local Z** so it extends *back over* the handle instead of floating in front of the tracked
point — see `HANDPOSITIONGUIDE.png` and the 00.16 notes in `port/RESUME.md`.

---

## Diagnostics on console

| What | Where |
|---|---|
| Bootstrap / pack selection | `/data/opensaber/godot/boot.log` |
| Godot engine log | `/data/godot-userdata/<Name>/<Name>.pck/logs/godot.log` |
| HUD reason for fallback | loader prints `GODOT_PS4_PACK_STATUS` |
| Transfer | FTP `CONSOLE_IP:2121`, `/data/pkg`, `/data/godot-games` |

Read logs over FTP; do not ask the user to read the screen when a log line exists.

---

## Checklist

- [ ] Project runs flat/Vulkan in the editor with an XR rig, interface chosen by name
- [ ] Export PCK from **Godot 4.3**, unencrypted
- [ ] `launch.txt` = single relative `<Name>/<Name>.pck` line
- [ ] `boot.log` shows `External project selected`, not "using bundled demo"
- [ ] Headset shows the scene (that is the "red circle" gate — do it before gameplay)
- [ ] Move hands appear at the controller, grab is proximity-based
- [ ] Quit via PS menu returns cleanly (check `godot.log` for errors after exit)
- [ ] Only then: package as own TITLE_ID app

## Hard limits worth saying out loud

- This loads **Godot 4.0–4.3** projects. A 4.4+ project must be downgraded or re-exported.
- PS Move has no buttons, so any game design that leans on A/B/trigger buttons needs a
  DualShock fallback decided up front.
- The loader runs PCK scripts as trusted code; there is no sandbox.
- "Installed and launched" is not "VR confirmed" — headset output is only proven by a
  person wearing it, and the log will not tell you the difference.
