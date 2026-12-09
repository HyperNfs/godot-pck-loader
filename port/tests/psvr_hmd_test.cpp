#include "../engine/ps4/psvr/hmd.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>

static HmdFieldOfView reported{1.2074f, 1.1813f, 1.2629f, 1.2629f};
static int fov_rc, close_rc, terminate_rc, initialize_rc, closes, terminates, opens;
static const char *missing;
static int initialize(const HmdInitializeParam *) { return initialize_rc; }
static int info(HmdDeviceInformation *out) { *out = {}; out->status = HMD_STATUS_READY; return 0; }
static int info_handle(int, HmdDeviceInformation *out) { return info(out); }
static int open_hmd(int, int, int, void *) { ++opens; return 7; }
static int fov(int, HmdFieldOfView *out) { *out = reported; return fov_rc; }
static int close_hmd(int handle) { assert(handle == 7); ++closes; return close_rc; }
static int terminate() { ++terminates; return terminate_rc; }
void log_printf(const char *, ...) {}

extern "C" int sceKernelDlsym(int module, const char *name, void **fn) {
    assert(module == 1);
    if (missing && !std::strcmp(missing, name)) { *fn = nullptr; return -1; }
#define SYMBOL(symbol, function) if (!std::strcmp(name, symbol)) { *fn = (void *)function; return 0; }
    SYMBOL("sceHmdInitialize", initialize)
    SYMBOL("sceHmdGetDeviceInformation", info)
    SYMBOL("sceHmdGetDeviceInformationByHandle", info_handle)
    SYMBOL("sceHmdOpen", open_hmd)
    SYMBOL("sceHmdGetFieldOfView", fov)
    SYMBOL("sceHmdClose", close_hmd)
    SYMBOL("sceHmdTerminate", terminate)
    *fn = nullptr;
    return -1;
}

int main() {
    HmdState state{};
    assert(!hmd_init(-1, &state));
    assert(!hmd_open(0, &state));
    initialize_rc = (int32_t)0x81110001; // Another owner's existing initialization.
    assert(!hmd_init(1, &state));
    assert(hmd_stop(1, &state) && terminates == 0 && closes == 0);
    initialize_rc = 0;
    assert(hmd_init(1, &state));
    assert(hmd_open(0, &state));
    const HmdFieldOfView calibration = state.fov;
    assert(state.handle == 7);
    assert(!std::memcmp(&calibration, &reported, sizeof(calibration)));
    assert(!hmd_init(1, &state) && state.initialized && state.handle == 7);
    int before = opens;
    assert(!hmd_open(0, &state) && opens == before && state.handle == 7);
    assert(hmd_stop(1, &state));
    assert(!state.initialized && state.handle == 0 && closes == 1 && terminates == 1);
    assert(hmd_stop(1, &state) && closes == 1 && terminates == 1);

    const float invalid[] = {0, -1, std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    for (unsigned field = 0; field < 4; ++field) {
        for (float bad : invalid) {
            float values[4] = {calibration.tan_out, calibration.tan_in, calibration.tan_top, calibration.tan_bottom};
            values[field] = bad;
            reported = {values[0], values[1], values[2], values[3]};
            assert(hmd_init(1, &state));
            before = closes;
            assert(!hmd_open(0, &state));
            assert(state.handle == 0 && closes == before + 1);
            assert(hmd_stop(1, &state));
        }
    }
    const float extremes[] = {std::numeric_limits<float>::max(), std::numeric_limits<float>::denorm_min()};
    for (float bad : extremes) {
        reported = {bad, bad, bad, bad};
        assert(hmd_init(1, &state));
        assert(!hmd_open(0, &state));
        assert(state.handle == 0);
        assert(hmd_stop(1, &state));
    }
    reported = calibration;
    fov_rc = -1;
    assert(hmd_init(1, &state));
    assert(!hmd_open(0, &state));
    assert(state.handle == 0);
    assert(hmd_stop(1, &state));

    fov_rc = 0;
    assert(hmd_init(1, &state));
    assert(hmd_open(0, &state));
    close_rc = -1;
    before = opens;
    assert(!hmd_reopen(0, &state));
    assert(state.handle == 7 && opens == before);
    before = terminates;
    assert(!hmd_stop(1, &state));
    assert(state.initialized && state.handle == 7 && terminates == before);
    assert(!hmd_init(1, &state) && state.handle == 7);
    close_rc = 0;
    reported = {0, 0, 0, 0};
    assert(!hmd_reopen(0, &state));
    assert(state.handle == 0 && !std::memcmp(&state.fov, &calibration, sizeof(calibration)));
    close_rc = -1;
    assert(!hmd_open(0, &state));
    assert(state.handle == 7); // Preserve failed calibration cleanup for stop/retry.
    before = opens;
    assert(!hmd_open(0, &state) && opens == before);
    close_rc = 0;
    terminate_rc = -1;
    assert(!hmd_stop(1, &state));
    assert(state.handle == 0 && state.initialized);
    before = closes;
    terminate_rc = 0;
    assert(hmd_stop(1, &state));
    assert(!state.initialized && closes == before);

    reported = calibration;
    assert(hmd_init(1, &state) && hmd_open(0, &state));
    missing = "sceHmdClose";
    assert(!hmd_stop(1, &state) && state.handle == 7 && state.initialized);
    missing = "sceHmdTerminate";
    assert(!hmd_stop(1, &state) && state.handle == 0 && state.initialized);
    before = closes;
    missing = nullptr;
    assert(hmd_stop(1, &state) && !state.initialized && closes == before);
    puts("PASS: HMD calibration, exclusive initialization, reopen/close/terminate failures and retryable cleanup");
}
