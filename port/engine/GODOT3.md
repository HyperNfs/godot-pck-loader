# Additional engine versions: Godot 3.5.1 bring-up

**Paused in favor of native PSVR/Open Saber.** The separate EGL/GLES/Zink build
completed with exit 0; no Godot 3 runtime or hardware GL test is complete.
See the workspace `PROGRESS_SUMMARY.md` for the current checkpoint.

## What is actually supported now

The console-confirmed runtime is Godot4.3. The loader accepts compatible Godot4
PCK v2 headers through4.3, but that header check is not proof every4.x export
will work. C#, native PC extensions, other resource/bytecode versions and missing
platform APIs remain separate compatibility issues.

Godot3is NOT supported yet. Do not relax the pack check or relabel a Godot3pack.
Newer Godot4exports also need a sufficiently new engine, not a version spoof.

## First additional target

Prioritize **Godot3.5.1**, because that is the version recorded in the user's
YOMI pack. Keep the working4.3runtime untouched while bringing it up separately;
no multi-runtime dispatch framework or new console package is implemented yet.

Official source:
https://github.com/godotengine/godot/tree/3.5.1-stable
Pinned revision: `6fed1ffa313c6760fa88b368ae580378daaef0f0`.
Private checkout: `~/ps4-godot-port-research/godot-3.5.1/`.

Unlike our4.3Vulkan backend, stock3.5.1uses GLES2/GLES3 renderers. The existing
Mesa PS4 checkout already provides a possible open graphics route:

    Godot GLES -> Mesa EGL -> Zink -> RADV/Vulkan -> native VideoOut

The source contains an Orbis EGL platform, real window surfaces and a GL triangle
probe. Source availability/configuration is NOT proof this path works on our PS4.
Do not use a surfaceless pbuffer as if it were a real display, and carry over the
required per-present SubmitDone policy from00.11.

## Work started

- Acquired/pinned official3.5.1source and located its GLES renderer registration.
- Configured a separate native static EGL/GLES/Zink build successfully, using the
  existing corrected OpenOrbis cross-file. No working4.3build was reconfigured.
- Separate native build completed with exit 0. No build remains active.
  Output: `~/ps4-godot-port-research/mesa-ps4/build-orbis-gl/`.
  Log: `~/ps4-godot-port-research/godot3-gles-build.log`.
  Recorded exit: `~/ps4-godot-port-research/godot3-gles-build.exit`.
  This proves library compilation, NOT a working Godot3runtime or hardware GL.

## Remaining work

1. Finish/link the graphics dependencies and validate a native EGL/GLES probe.
2. Adapt a real Godot3PS4 platform: EGL context/presentation, startup, filesystem,
   timing, DS4 input, audio and shutdown checkpoints. The3.x OS/Input/rendering
   APIs are not drop-in replacements for4.3's.
3. Compile/package and console-test a simple3.5.1project before game claims.
4. Only then consider pack selection between independent verified runtimes.

For YOMI specifically, its essential tbfg GDNative classes need PS4 code too.
The supplied Windows/Linux library binaries are not a PS4 build. No game/tbfg
source was supplied. A working3.5.1engine alone does not make YOMI runnable.
See workspace `games/YOMI-Hustle-COMPATIBILITY.md`.

The user subsequently confirmed 00.11 closes without crashing. This separate
work did not replace that build, change the user's selector or touch Steam files.
Priority returned to the native VR integration; resume Godot 3 only when requested.
