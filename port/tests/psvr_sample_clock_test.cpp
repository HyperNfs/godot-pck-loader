#include "../engine/ps4/psvr/sample_clock.h"
#include <cassert>
#include <cstdio>

int main()
{
    PsvrSampleClock clock;
    assert(!clock.fresh(0, 1));
    assert(!clock.fresh(UINT64_MAX - 10, 10)); // First sample, unrelated epoch.
    assert(!clock.fresh(UINT64_MAX - 10, 20)); // Must observe an advance.
    assert(clock.fresh(UINT64_MAX - 9, 30));
    assert(clock.fresh(UINT64_MAX - 9, 250030));
    assert(!clock.fresh(UINT64_MAX - 9, 250031));
    assert(clock.fresh(UINT64_MAX - 8, 300000));
    assert(!clock.fresh(UINT64_MAX - 8, 299999)); // App clock moved backwards.
    assert(!clock.fresh(1, 300001)); // New SDK epoch/reconnect: wait for advance.
    assert(clock.fresh(2, 300002));
    assert(!clock.fresh(0, 300003));
    assert(!clock.fresh(2, 300004));
    assert(clock.fresh(3, 300005));
    std::puts("PASS: tracking freshness, independent epochs, initial advance, stale samples and clock rollback");
}
