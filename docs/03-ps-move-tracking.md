# 3 · PS Move tracking

Two Moves through the same VrTracker pipeline, plus libSceMove for their buttons. Slot order, button bits, and why a Move that is visible but not tracked must hide instead of freezing.

### 3.1 Init and identification

```cpp
int rc = sceMoveInit();                       // 0x80ee0002 = ALREADY_INIT: borrow, never term
if (rc != 0 && (uint32_t)rc != 0x80ee0002u) return false;
g_owns_init = (rc == 0);
for (int slot = 0; slot < 2; ++slot) {
    handle[slot] = sceMoveOpen(user, 0, slot);   // slot 0 = left, slot 1 = right
}
```

- Max **two** Move controllers: `MOVE_MAX = 2` (hardware/SDK limit).
- Left/right is **SDK slot order**, nothing else. The code marks this as a shortcut:
  `// shortcut: SDK slot 0/1 maps to left/right; add reassignment when needed.`
  There is no per-controller serial, colour or LED-based identification. If a user holds
  them swapped, the hands swap.
- Priority when choosing the user/slots: the playing user's own Moves first, then that
  user's DualShock 4, then other users'. Implemented in `tracker_register_device` by owner
  comparison; it matters on a shared console.
- Move is **optional**: if `libSceMove` fails to load or no controller answers, headset
  tracking still starts and the game gets no hands (only an error line).

### 3.2 Reading pose and buttons

Pose comes from the *tracker*, buttons from *libSceMove* — two different services:

```cpp
// per frame, per slot
MoveData data{};                                   // 0x40 bytes
int rc = sceMoveReadStateLatest(handle, &data);
if (rc == 0 && data.timestamp > 0 && clock.fresh(data.timestamp, now)) {
    c.buttons = data.buttons;
    c.trigger = data.trigger;                      // 0..255
}
// tracker side
tracker_update_device(&c.track);                   // sceVrTrackerGetResult(handle=Move)
c.tracked = last_rc == 0 && status == 1 && fresh &&
            (position_quality == 6 || position_quality == 9) &&
            (orientation_quality == 6 || orientation_quality == 9) && valid_pose(...);
```

`MoveData` layout used: `float accelerometer[3]; float gyro[3]; uint32_t buttons;
uint8_t trigger; uint8_t reserved[...]; uint64_t timestamp; ...` (offsets fixed by the SDK;
do not re-declare it yourself — the official `orbis/Move.h` struct is what is compiled).

Button bits (`MOVE_BUTTON_*`, `port/engine/ps4/psvr/move.h`):

| Bit | Value | Exposed to Godot as |
|---|---|---|
| `MOVE` | `0x0004` | `move_button`, and contributes to `trigger_click` |
| `START` | `0x0008` | `menu_button` |
| `TRIANGLE` | `0x0010` | `triangle_button` |
| `CIRCLE` | `0x0020` | `by_button` |
| `CROSS` | `0x0040` | `ax_button` |
| `SQUARE` | `0x0080` | `square_button` |
| trigger | `0..255` | `trigger` = value/255, `trigger_click` = `trigger >= 128 || MOVE` |

Not exposed: PS button, Move's analog trigger as a separate axis, rumble (no
`sceMoveSetVibration` call anywhere), orientation of the sphere colour. Haptics do not
exist in this stack.

### 3.3 Delivery into Godot

```cpp
hands[i]->set_tracker_type(XRServer::TRACKER_CONTROLLER);
hands[i]->set_tracker_name(i == 0 ? "left_hand" : "right_hand");
hands[i]->set_tracker_hand(i == 0 ? XRPositionalTracker::TRACKER_HAND_LEFT
                                  : XRPositionalTracker::TRACKER_HAND_RIGHT);
hands[i]->set_tracker_profile("psmove");
XRServer::get_singleton()->add_tracker(hands[i]);
...
hands[i]->set_input("trigger", float(c.trigger) / 255.0f);
...
hands[i]->set_pose("default", transform, Vector3(), Vector3(), confidence);
```

Grip/model offsets deliberately stay in the game (`saber.offset_rot = Vector3(-90,0,0)` in
Open Saber), because the right offset depends on the held object, not on PSVR.

Confidence is `HIGH` only when **both** qualities are `9`; `6` (partial, e.g. one LED
occluded) is published as `LOW` rather than being hidden.

---

---

Next: [Stereoscopic rendering](04-stereo-rendering.md)
