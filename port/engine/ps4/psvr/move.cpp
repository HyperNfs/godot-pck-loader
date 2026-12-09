// SPDX-License-Identifier: MIT
// Tracking subset of ALVR-PS4 client/src/move.cpp (Nicolas Riera, 2026).
#include "move.h"
#include "log.h"
#include <math.h>
#include <string.h>
#include <orbis/libkernel.h>

struct MoveData {
    float accelerometer[3], gyro[3];
    uint16_t buttons, trigger;
    uint16_t ext_status, ext_digital0, ext_digital1, ext_analog[4];
    uint8_t ext_custom[5];
    int64_t timestamp;
    int32_t count;
    float temperature;
};
static_assert(sizeof(MoveData) == 0x40, "MoveData size");

static int (*p_open)(int32_t, int32_t, int32_t);
static int (*p_read)(int32_t, MoveData *);
static int (*p_close)(int32_t);
static int (*p_term)();
static MoveController *g_owner;
static bool g_stopping, g_owns_init;
static const uint64_t RETRY_US = 2000000;

static void *resolve(int module, const char *name)
{
    void *fn = nullptr;
    if (sceKernelDlsym(module, name, &fn) != 0 || !fn) {
        LOG("move: symbol %s not found", name);
        return nullptr;
    }
    return fn;
}

bool move_start(int module, int user, MoveController ctl[MOVE_MAX])
{
    if (!ctl || module < 0 || user < 0 || g_owner)
        return false;
    auto init = (int (*)())resolve(module, "sceMoveInit");
    p_open = (int (*)(int32_t, int32_t, int32_t))resolve(module, "sceMoveOpen");
    p_read = (int (*)(int32_t, MoveData *))resolve(module, "sceMoveReadStateLatest");
    p_close = (int (*)(int32_t))resolve(module, "sceMoveClose");
    p_term = (int (*)())resolve(module, "sceMoveTerm");
    if (!init || !p_open || !p_read || !p_close || !p_term)
        return false;
    const int rc = init();
    LOG("sceMoveInit -> 0x%08x", (unsigned)rc);
    // ALREADY_INIT: borrow the service, but never terminate another owner's init.
    if (rc != 0 && (uint32_t)rc != 0x80ee0002u)
        return false;
    g_owns_init = rc == 0;
    g_owner = ctl;
    g_stopping = false;
    for (int i = 0; i < MOVE_MAX; ++i) {
        ctl[i] = {};
        ctl[i].owner = user;
    }
    return true;
}

static bool valid_pose(const TrackedDevice &d)
{
    if (!d.has_position || !d.has_orientation)
        return false;
    for (float v : d.position)
        if (!isfinite(v))
            return false;
    float norm = 0;
    for (float v : d.orientation) {
        if (!isfinite(v))
            return false;
        norm += v * v;
    }
    return isfinite(norm) && norm >= 0.001f;
}

void move_update(MoveController ctl[MOVE_MAX])
{
    if (!ctl || g_owner != ctl || g_stopping)
        return;
    const uint64_t now = sceKernelGetProcessTime();
    for (int i = 0; i < MOVE_MAX; ++i) {
        MoveController &c = ctl[i];
        c.tracked = false;
        c.buttons = c.trigger = 0;
        if (c.handle < 0) {
            if (now < c.next_retry_us)
                continue;
            c.handle = p_open(c.owner, 0, i);
            LOG("sceMoveOpen(slot %d) -> 0x%08x", i, (unsigned)c.handle);
            c.next_retry_us = now + RETRY_US;
            if (c.handle < 0)
                continue;
            c.next_retry_us = 0;
        }
        MoveData data{};
        const int rc = p_read(c.handle, &data);
        const bool connected = rc == 0;
        if (connected != c.connected) {
            LOG("move slot %d: %s (ReadStateLatest 0x%08x)", i,
                connected ? "connected" : "disconnected", (unsigned)rc);
            c.connected = connected;
            c.clock = c.input_clock = {};
            c.next_retry_us = 0;
        }
        if (!connected) {
            if (c.track.registered && now >= c.next_retry_us) {
                if (!tracker_unregister_device(&c.track))
                    c.next_retry_us = now + RETRY_US;
            }
            continue;
        }
        if (data.timestamp > 0 && data.trigger <= 255 && c.input_clock.fresh(data.timestamp, now)) {
            c.buttons = data.buttons;
            c.trigger = data.trigger;
        }
        if (!c.track.registered && now >= c.next_retry_us) {
            if (!tracker_register_device(&c.track, TRACKER_DEVICE_MOVE, c.handle, c.owner))
                c.next_retry_us = now + RETRY_US;
        }
        if (!c.track.registered)
            continue;
        tracker_update_device(&c.track);
        const bool fresh = c.clock.fresh(c.track.timestamp, now);
        // SDK-predicted poses still need a fresh optical observation; no frozen tracked hand.
        c.tracked = c.track.last_rc == 0 && c.track.status == 1 && fresh &&
            (c.track.position_quality == 6 || c.track.position_quality == 9) &&
            (c.track.orientation_quality == 6 || c.track.orientation_quality == 9) && valid_pose(c.track);
    }
}

bool move_stop(MoveController ctl[MOVE_MAX])
{
    if (!g_owner)
        return true;
    if (g_owner != ctl)
        return false;
    g_stopping = true;
    bool clean = true;
    for (int i = 0; i < MOVE_MAX; ++i) {
        MoveController &c = ctl[i];
        c.tracked = c.connected = false;
        c.buttons = c.trigger = 0;
        if (!tracker_unregister_device(&c.track)) {
            clean = false;
            continue;
        }
        if (c.handle < 0)
            continue;
        const int rc = p_close(c.handle);
        LOG("sceMoveClose(slot %d) -> 0x%08x", i, (unsigned)rc);
        if (rc != 0) {
            clean = false;
            continue;
        }
        c.handle = -1;
    }
    if (!clean)
        return false;
    if (g_owns_init) {
        const int rc = p_term();
        LOG("sceMoveTerm -> 0x%08x", (unsigned)rc);
        if (rc != 0)
            return false;
    }
    g_owns_init = false;
    g_owner = nullptr;
    return true;
}
