#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "../engine/ps4/profile_ps4.h"
int main() {
    char id[9] = "sentinel";
    for (int32_t invalid : {int32_t(-1), int32_t(0), int32_t(-2)}) {
        assert(!ps4_profile_id(0, invalid, id) && strcmp(id, "sentinel") == 0);
    }
    assert(!ps4_profile_id(-1, 0x10000001, id) && strcmp(id, "sentinel") == 0);
    assert(ps4_profile_id(0, 0x10000001, id) && strcmp(id, "10000001") == 0);
    assert(ps4_profile_id(0, 0x7fffffff, id) && strcmp(id, "7fffffff") == 0);
    puts("PASS: native launch-account ID, fixed-width safe path and unchanged output on unavailable identity");
}
