# 6 · Build, package, install

From a Godot 4.3 checkout plus this repository to an installable `.pkg` on the console. Every
command below is the one that produced the shipped builds; nothing here is reconstructed from
memory.

## 6.1 Prerequisites

| Need | Why |
|---|---|
| Godot **4.3-stable** source (`77dcf97`) | the port tracks this exact revision; 4.4+ is a different engine (see [limits](08-limitations.md)) |
| OpenOrbis PS4 toolchain (`~/ps4-tools/OpenOrbis/PS4Toolchain`) | `clang` targeting `x86_64-pc-freebsd12-elf`, `create-fself`, `pkg_*` |
| Mesa built for Orbis (`libvulkan_radeon.a`) | Vulkan on GNM; the WSI also owns the VideoOut lease VR needs |
| `orbis-compat` | POSIX/libc shims the engine links against |
| Termux `python3`, `scons`, `git` | build and packaging |

## 6.2 Drop the platform in

The platform layer is a directory plus three patches, so it survives engine updates as a diff:

```sh
git clone --depth 1 --branch 4.3-stable https://github.com/godotengine/godot ~/godot-4.3
ln -s "$PWD/port/engine/ps4" ~/godot-4.3/platform/ps4
cd ~/godot-4.3
git apply /path/to/port/engine/patches/godot-4.3-*.patch
```

`patches/` also carries the Mesa and `create-fself` patches used on this device. Each patch is
self-contained and named after the file it changes.

## 6.3 Pick the app variant

`platform/ps4/detect.py` accepts one opt-in app name:

```sh
scons platform=ps4 ps4_app=loader   target=template_debug \
      debug_symbols=no optimize=size lto=none -j3
scons platform=ps4 ps4_app=opensaber target=template_debug \
      debug_symbols=no optimize=size lto=none -j3
```

- `loader` → `GDOT00001`: boots, reads `/data/godot-games/launch.txt`, runs whatever PCK it names.
- `opensaber` → `OSAB00001`: the standalone game; its PCK is baked into the package.

Output: `bin/godot.ps4.template_debug.x86_64.elf` (~81 MB packaged, ~31 s incremental build).
To add your own app, add its name to the allowlist in `detect.py` and its defines to
`ps4/SCsub` (that is the whole mechanism — see [reuse](09-reuse-for-other-ports.md)).

## 6.4 Package

`port/engine/package_diagnostic.py` (loader) and the game packager do the same six things:

1. export the project PCK with a **stock Godot 4.3 host** (`--export-pack`, text scripts),
2. stage `libSceFios2.prx` + `libc.prx` from the SDK,
3. build the SELF with `create-fself --paid 0x3800000000000011 --sdkver 0x05508001`,
4. write `param.sfo` with `ATTRIBUTE=0x04004000` (PSVR flag) and `CATEGORY=gd`,
5. assemble a fake-PKG (`pkg_build` helper from OpenOrbis' `orbis-pub-cmd` or the local
   `pkg_*` scripts),
6. run `pkg_validate` and write `SHA256SUMS.txt`.

**Without `--paid / --sdkver` the console installs the package and then reports "corrupted
data"** — that is the single most common packaging mistake, and it looks like a bad upload.

Icon sizes are asserted by the packager: `icon0.png` 512×512, save-data image 228×128.

## 6.5 Install and select

```sh
# console, anonymous GoldHEN FTP
ftp CONSOLE_IP 2121        # put the .pkg in /data/pkg, install from debug settings
```

Then either install the loader package once and drop PCKs in later, or install a standalone
package per game. For the loader route:

```sh
python3 tools/install_pck.py --pck ./YourGame.pck --name YourGame            # dry run
python3 tools/install_pck.py --pck ./YourGame.pck --name YourGame --apply    # upload + verify
```

`install_pck.py` applies the same header guard as the native loader, uploads the PCK and
`launch.txt`, then re-downloads both and compares SHA256. It is dry-run unless `--apply`, so
writing to a console is always deliberate.

## 6.6 First launch

Watch these two files, in this order:

```sh
ftp> get /data/opensaber/godot/boot.log            # loader picked the pack? exit code?
ftp> get /data/godot-userdata/YourGame/YourGame.pck/logs/godot.log
```

`boot.log` lines:

```
PCK: External project selected (fresh startup; separate userdata); path=/data/godot-games/YourGame/YourGame.pck
Main::setup returned 0
Entering Godot main loop
```

A `Main::setup` return of `2` with `USER ERROR: PS4 requires the native Vulkan rendering
driver.` means the project is set to **GL Compatibility**; switch it to Mobile or Forward+
before exporting (the console has no OpenGL).

## 6.7 Rollback

The loader never modifies an installed game. Delete the project folder under
`/data/godot-games`, point `launch.txt` somewhere else, or delete `launch.txt` and the
bundled demo loads. For standalone packages keep the previous one installed until the new one
is confirmed.

---

Next: [Verification](07-verification.md)
