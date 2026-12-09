# 8 · Limits and honest gaps

What this port does not do, stated plainly, so nobody debugs a limitation as if it were a bug.

Could a fresh agent, given this document set + the console, build a
Godot app whose head follows the PSVR and whose hands follow the Move controllers?

**Yes for the tracking demo, via route A (PCK through GDOT00001).** Everything needed is
present and each step has a command, a file, or a log line above. The unknowns in §8 do not
block it; they are quality/accuracy questions, not missing plumbing.

Known gaps to state honestly up front:

1. **No console run of *this* demo yet.** The engine path is proven by Open Saber; the
   starter scene is only host-checked.
2. **Standalone TITLE_ID needs the 3-file engine patch** in §6.6. Until then, "own app"
   means "own PCK loaded by GDOT00001".
3. **No body tracking.** The PS4 Camera is wired only as the tracker's frame source. Any
   "full body" promise is future work (§7).
4. **Move identity is slot order + no haptics**, so asymmetric gameplay must tolerate
   swapped controllers.
5. **No recalibration call** on PS-menu return; a drifting play space currently needs an app
   restart or a game-side recentre.

If a later agent needs raw SDK calls instead of the engine interface (e.g. a native module),
the minimum correct sequence is §2.1 → §2.3 → §3.2 → §4.4, in that order; deviating from it
(config before camera, tracker before HMD handle, submit before a valid pose) reproduces the
failures documented in §8.

---

---

Back to [README](../README.md)
