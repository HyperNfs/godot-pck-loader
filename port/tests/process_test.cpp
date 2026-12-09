// SPDX-License-Identifier: MIT
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#define _exit ps4_test_exit
#include "../engine/ps4/process_ps4.cpp"
#undef _exit

struct WaitingForShell {};
static int logged_status, log_calls, warnings, sleeps, checkpoints, checkpoint_result;
extern "C" int32_t sceKernelDebugOutText(int32_t, const char *format, ...) {
    va_list args;
    va_start(args, format);
    if (std::strstr(format, "shutdown is not implemented")) {
        logged_status = va_arg(args, int);
        ++log_calls;
    } else {
        assert(std::strstr(format, "parked suspend checkpoint failed"));
        assert(va_arg(args, unsigned) == unsigned(checkpoint_result));
        ++warnings;
    }
    va_end(args);
    return 0;
}
extern "C" int32_t sceGnmSubmitDone() {
    ++checkpoints;
    return checkpoint_result;
}
extern "C" int32_t sceKernelUsleep(unsigned int delay) {
    assert(delay == 16667);
    ++sleeps;
#ifdef VULKAN_ENABLED
    assert(checkpoints == sleeps); // Checkpoint precedes every wait, not just the first.
#else
    assert(checkpoints == 0);
#endif
    if (sleeps == 2) throw WaitingForShell{};
    return 0;
}
int main() {
    const int codes[] = {0, 42}, results[] = {0, -7};
    for (int code : codes) for (int result : results) {
        log_calls = warnings = sleeps = checkpoints = 0;
        checkpoint_result = result;
        try { ps4_test_exit(code); assert(false); } catch (const WaitingForShell &) {}
        assert(log_calls == 1 && logged_status == code && sleeps == 2);
#ifdef VULKAN_ENABLED
        assert(checkpoints == 2 && warnings == (result != 0 ? 1 : 0));
#else
        assert(checkpoints == 0 && warnings == 0);
#endif
    }
    std::puts("PS4 exit containment PASS: no refused exit APIs, repeated suspend checkpoints, bounded failures and headless guard");
}
