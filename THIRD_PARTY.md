# Third-party components

None of these are covered by this repository's MIT licence (`LICENSE`). They are listed here
because the packaged artifacts either link, embed or stage them.

| Component | Licence | Where it ends up |
|---|---|---|
| [Godot Engine](https://github.com/godotengine/godot) 4.3-stable | MIT | the engine binary inside every package |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | GPL-3.0 | builds the SELF; text in `port/engine/licenses/OpenOrbis-GPL-3.0.txt` |
| [ALVR-PS4](https://github.com/PlayStationVR/ALVR-PS4) PS Move tracking, commit `3889e303` | MIT | `port/engine/ps4/psvr/move.*`, notice in `port/engine/ps4/psvr/LICENSE.txt` |
| Mesa / RADV PS4 Vulkan ICD | MIT | linked into the engine |
| `libSceFios2.prx`, `libc.prx` (Sony) | proprietary | **staged into packages by the packager, not distributed by this repo** |

The GPL-3.0 toolchain obligations apply to anyone redistributing a built SELF: the corresponding
sources are OpenOrbis plus the patches in `port/engine/patches/`. The Sony system modules are a
separate question entirely — supply them from your own toolchain, and do not assume this project's
licence covers them.
