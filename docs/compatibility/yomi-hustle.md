# YOMI Hustle: why the current PS4 loader falls back

Inspected the user's files on the PS4 read-only. No game files or selector were
modified. No Steam game assets/scripts are included in this report.

## Confirmed facts

- Pack: `/data/godot-games/YOMI_Hustle/YourOnlyMoveIsHUSTLE.pck`.
- Header: Godot **3.5.1**, **PCK format 1**. Index contains 5,452 entries.
- Current PS4 engine: Godot **4.3**, accepting compatible unencrypted PCK v2.
- `res://bin/FGCharacter.gdns` is a NativeScript named FGCharacter, referencing
  `res://lib/lib.tres`. The pack also defines native Simulation, FGObject,
  FixedMath, NativeMethods and HelloWorld classes.
- That GDNativeLibrary manifest specifies:
  - Windows.64: `res://lib/tbfg.dll`, with `res://lib/vcruntime140.dll` dependency.
  - X11.64: `res://lib/tbfg.so`.
  - No PS4 implementation is declared.
- The uploaded directory also contains Windows/Linux executables, tbfg libraries
  and Linux `libsteam_api.so`. Steam-related compiled scripts exist in the pack.
  Their presence does not establish which Steam features are optional.

## What this means

This is not a missing-path bug in the loader. Removing the version check,
renaming the pack, or changing its header does not convert Godot3resources or
GDScript bytecode into Godot4content. PC native binaries also do not become
OpenOrbis/PS4 libraries just because the CPU architecture matches.

A native port would need a compatible Godot3runtime (including a PS4 renderer),
a PS4 build/port of the essential tbfg GDNative implementation, and review of
Steam/input/platform integration. Godot4uses a different native extension API.
No tbfg/game source suitable for cross-compiling has been supplied. A small
repository search did not locate one; that is not proof it cannot be obtained.

**YOMI is not runnable in this loader yet.** The supplied Steam binaries alone
are not a straightforward source-port input. Game/tbfg source or an independently
working compatibility layer is the next prerequisite; no runnable port is promised.

00.11shows the detected incompatible engine/pack version on the fallback HUD.
Squash the Creeps has been confirmed working in00.10. Its success does not imply
support for arbitrary Steam games.
