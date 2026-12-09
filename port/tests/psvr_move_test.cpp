// Real tracking-only Move owner; SDK and existing tracker boundary are mocked.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include "../engine/ps4/psvr/move.cpp"

static std::string failure, missing;
static uint64_t now = 1000000, sample[2] = {1000000000, 2000000000};
static bool connected[2], fail_open[2], bad_pose, zero_rotation, advancing = true;
static uint32_t quality = 9;
static uint16_t buttons[2] = {}, trigger[2] = {};
static bool input_advancing = true;
static int64_t input_time = 1;
static int opens[2], closes[2], inits, terms, reads;
void log_printf(const char *, ...) {}
static bool fails(const char *stage) { return failure == stage; }
static int init() { ++inits; return fails("init") ? -1 : (fails("borrowed") ? (int32_t)0x80ee0002u : 0); }
static int open_device(int32_t user, int32_t type, int32_t index) {
    assert(user == 5 && type == 0 && index >= 0 && index < 2);
    ++opens[index]; return fail_open[index] ? -5 : 20 + index;
}
static int read_device(int32_t handle, MoveData *out) {
    assert(handle == 20 || handle == 21); ++reads;
    if (input_advancing) input_time = now;
    out->timestamp = input_time;
    out->buttons = buttons[handle - 20]; out->trigger = trigger[handle - 20];
    return connected[handle - 20] ? 0 : -4;
}
static int close_device(int32_t handle) {
    assert(handle == 20 || handle == 21); ++closes[handle - 20];
    return fails("close") && handle == 20 ? -1 : 0;
}
static int terminate() { ++terms; return fails("term") ? -1 : 0; }
extern "C" int sceKernelDlsym(int module, const char *name, void **fn) {
    assert(module == 3); *fn = nullptr;
    if (missing == name) return -1;
#define SYMBOL(symbol, function) if (!std::strcmp(name, symbol)) { *fn = (void *)function; return 0; }
    SYMBOL("sceMoveInit", init)
    SYMBOL("sceMoveOpen", open_device)
    SYMBOL("sceMoveReadStateLatest", read_device)
    SYMBOL("sceMoveClose", close_device)
    SYMBOL("sceMoveTerm", terminate)
#undef SYMBOL
    assert(false && "Tracking must not import HID, vibration, manual LEDs or streaming");
    return -1;
}
extern "C" uint64_t sceKernelGetProcessTime(void) { return now; }
bool tracker_register_device(TrackedDevice *d, uint32_t type, int handle, int owner) {
    assert(type == TRACKER_DEVICE_MOVE && owner == 5 && !d->registered);
    if (fails("register")) return false;
    *d = {}; d->handle = handle; d->type = type; d->owner = owner; d->registered = true;
    return true;
}
bool tracker_unregister_device(TrackedDevice *d) {
    if (d->registered && fails("unregister") && d->handle == 20) return false;
    d->registered = false; return true;
}
void tracker_update_device(TrackedDevice *d) {
    assert(d->registered);
    d->last_rc = fails("result") ? -7 : 0;
    if (d->last_rc) return;
    const int index = d->handle - 20;
    assert(index >= 0 && index < 2);
    if (advancing) ++sample[index];
    d->timestamp = sample[index];
    d->status = 1; d->position_quality = d->orientation_quality = quality;
    d->has_position = d->has_orientation = true;
    d->position[0] = bad_pose ? NAN : 0.5f; d->position[1] = 1; d->position[2] = -1;
    d->orientation[0] = d->orientation[1] = d->orientation[2] = 0;
    d->orientation[3] = zero_rotation ? 0 : 1;
}
static void frame(MoveController c[MOVE_MAX]) { now += 16000; move_update(c); }
int main() {
    MoveController c[2], other[2];
    assert(c[0].handle == -1 && move_stop(c));
    assert(!move_start(-1, 5, c) && !move_start(3, -1, c));
    for (const char *symbol : {"sceMoveInit", "sceMoveOpen", "sceMoveReadStateLatest", "sceMoveClose", "sceMoveTerm"}) {
        missing = symbol; int before = inits;
        assert(!move_start(3, 5, c) && inits == before && !g_owner);
    }
    missing.clear(); failure = "init";
    assert(!move_start(3, 5, c) && !g_owner && terms == 0);
    failure.clear(); assert(move_start(3, 5, c));
    assert(!move_start(3, 5, other) && !move_stop(other));
    frame(c); assert(c[0].handle == 20 && c[1].handle == 21 && !c[0].connected && !c[0].tracked);
    connected[0] = true;
    frame(c); assert(c[0].track.registered && !c[0].tracked);
    frame(c); assert(c[0].tracked && !c[1].tracked);
    connected[1] = true; frame(c); frame(c);
    assert(c[0].tracked && c[1].tracked);
    buttons[0] = MOVE_BUTTON_START | MOVE_BUTTON_CROSS; trigger[1] = 192;
    frame(c);
    assert(c[0].buttons == buttons[0] && c[1].trigger == 192);
    input_advancing = false; now += 250001; move_update(c);
    assert(c[0].buttons == 0 && c[1].trigger == 0);
    input_advancing = true; frame(c);
    assert(c[0].buttons == buttons[0] && c[1].trigger == 192);
    trigger[1] = 256; frame(c); assert(c[1].trigger == 0);
    trigger[1] = 0; buttons[0] = 0; frame(c);
    assert(c[0].buttons == 0 && c[1].trigger == 0);
    advancing = false; now += 250001; move_update(c);
    assert(!c[0].tracked && !c[1].tracked);
    advancing = true; frame(c); assert(c[0].tracked && c[1].tracked);
    for (uint32_t q : {0u, 3u, 99u}) {
        quality = q; frame(c); assert(!c[0].tracked && !c[1].tracked);
    }
    quality = 6; frame(c); assert(c[0].tracked && c[1].tracked);
    quality = 9; bad_pose = true; frame(c); assert(!c[0].tracked && !c[1].tracked);
    bad_pose = false; zero_rotation = true; frame(c); assert(!c[0].tracked);
    zero_rotation = false; failure = "result"; frame(c); assert(!c[0].tracked);
    failure.clear(); frame(c); assert(c[0].tracked);
    buttons[0] = MOVE_BUTTON_START; frame(c); assert(c[0].buttons == MOVE_BUTTON_START);
    connected[0] = false; frame(c);
    assert(c[0].buttons == 0 && c[0].trigger == 0);
    assert(!c[0].tracked && !c[0].track.registered && c[0].handle == 20);
    connected[0] = true; frame(c); assert(!c[0].tracked);
    frame(c); assert(c[0].tracked && opens[0] == 1 && opens[1] == 1);
    failure = "unregister";
    int before = terms;
    assert(!move_stop(c) && c[0].track.registered && c[0].handle == 20 && closes[0] == 0 && terms == before);
    assert(c[1].handle == -1 && closes[1] == 1);
    int read_before = reads; frame(c); assert(reads == read_before); // Teardown cannot reopen or poll.
    failure = "close"; assert(!move_stop(c) && !c[0].track.registered && c[0].handle == 20 && closes[1] == 1);
    failure = "term"; assert(!move_stop(c) && c[0].handle == -1);
    int close_before = closes[0];
    failure.clear(); assert(move_stop(c) && move_stop(c) && closes[0] == close_before && !g_owner);
    fail_open[1] = true; assert(move_start(3, 5, c)); frame(c);
    assert(c[0].handle == 20 && c[1].handle < 0);
    int open_before = opens[1]; fail_open[1] = false; frame(c); assert(opens[1] == open_before);
    now += RETRY_US; frame(c); frame(c); assert(c[1].handle == 21 && c[1].tracked);
    assert(move_stop(c));
    assert(move_start(3, 5, c)); failure = "register"; frame(c);
    assert(!c[0].track.registered); failure.clear(); frame(c); assert(!c[0].track.registered);
    now += RETRY_US; frame(c); frame(c); assert(c[0].tracked && c[1].tracked);
    assert(move_stop(c));
    failure = "borrowed"; before = terms;
    assert(move_start(3, 5, c) && !g_owns_init); frame(c); frame(c);
    assert(c[0].tracked && c[1].tracked);
    failure = "term";
    assert(move_stop(c) && terms == before); // Borrowed service is never terminated.
    failure.clear();
    puts("PASS: Move discovery/reconnect, stale/lost/invalid poses and buttons, releases, retry limits, ownership and retryable teardown");
}
