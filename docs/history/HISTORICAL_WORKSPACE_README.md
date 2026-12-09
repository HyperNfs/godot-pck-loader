# Open Saber PS4 workspace

**Latest checkpoint: [PROGRESS_SUMMARY.md](PROGRESS_SUMMARY.md)** — complete
milestones, confirmed 00.11 clean-closing baseline, current unshipped VR work
and next steps. Development is paused at the user's request (2026-10-24).
The older test-status notes below predate that confirmation.

Everything user-facing for this port is grouped here:

- `game/` — the complete original Godot game and the PS4 engine port in
  `game/port/engine/`. This is the real game-port source, not the old remake.
- `game/port/demo-3d/` — the small standalone Godot 3D test project: lit meshes,
  orbit camera, physics ball and FPS/runtime display.00.09 adds DS4 controls
  (user confirmed00.09works).00.10uses it as the fallback when no external
  PCK is selected. No VR yet.
- `native-reference/` — the earlier native prototype, kept separate as a source
  of working PSVR/Move hardware code. It is not the Godot game runtime.
- `builds/` — versioned test PKGs, checksums and upload receipts.
- `games/SquashTheCreeps/` — Godot4.3/Mobile editable project and exported PCK.
  Import `project/project.godot` from that folder in the phone editor; see its
  README for controls/attribution. User confirmed this game runs on PS4 in00.10.

Current shared workspace:
`/storage/emulated/0/projects/godotstuff/OpenSaberPS4/`

Termux compatibility links still work:
`~/open-saber-godot-ps4` points to `game/`;
`~/open-saber-ps4` points to `native-reference/`.

Native tools, SDKs, compiler output and private/raw console logs intentionally
stay in Termux home under `~/ps4-tools/`, `~/ps4-godot-port-research/` and
`~/ps4-saber-research/`. Shared Android storage is noexec; executable tools cannot
simply be moved here. Raw kernel logs contain unrelated system details.

## Current test status

Do not launch 00.07 again. Its rendering works, but its timed process exit
causes SIGSYS and may hang PS4 crash reporting, requiring reboot/rejailbreak.

00.08 runs the autonomous 3D demo on PS4 at59–60FPS through50seconds, with
working physics, BUT crashes when the user closes the app. It is a rendering
baseline, not a fully stable application. See `builds/00.08/CONSOLE_RESULT.md`.
Lifecycle/suspend/close, getcwd/filesystem and shader-cache errors remain open.
Do not repeatedly reproduce the crash.

Per the user's next requested step,00.09 now adds native DS4 input to Godot.
The user installed00.09and confirmed it works. Keep its local package as the
input/rendering baseline. It is NOT a fix for the closing crash.

00.10external PCK loader: user confirmed Squash runs on PS4. A selected PCK
boots its own project/autoloads and separate userdata/logs. Only trusted packs;
no GUI picker, hot switching or native-extension runtime was added. Audio/saves
are not fully tested. Local00.10package/symbols remain as the game baseline.

00.11candidate: `builds/00.11/Godot-GPU-Diagnostic-00.11.pkg`.
Uploaded/RETR+SHA256 verified at `/data/pkg/Godot-GPU-Diagnostic-00.11.pkg`.
Kernel logs identify missing SubmitDone during suspend as the close fault.
00.11enables Mesa's existing frame checkpoint and continues it while parked.
It passes host/native package checks; console suspend/close test is pending.
Install11over10, render, use the PS menu and close ONCE. Do not repeatedly
reproduce a fault. Explicit game quit is still containment, not normal exit.

Your current `/data/godot-games/launch.txt` still selects YOMI; it was NOT
changed on upload. YOMI is Godot3.5.1/PCK1and needs native tbfg GDNative code
for PS4; it does not run in this Godot4loader.00.11shows why on the fallback
HUD. See `games/YOMI-Hustle-COMPATIBILITY.md`. Steam files alone aren't a
straightforward native source port. To choose Squash, with the app closed set
launch.txt's line to `SquashTheCreeps/SquashTheCreeps.pck`.

Only the older remote00.10installer was removed after00.11verification. Local
history, installed apps, game packs and saves were preserved. See builds/00.11
for instructions/checksums/receipt. Closing is not claimed fixed yet.

Read `game/port/RESUME.md` for the latest checkpoint and `game/port/STATUS.md`
for details. Older notes/receipts retain historical delivery paths from before
consolidation; the current locations are the ones above. Do not combine the
native prototype executable with the Godot game resource pack.
