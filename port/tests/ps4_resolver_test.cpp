#include "../engine/ps4/resolve_ps4.h"
#include <cassert>
#include <cstdio>
#include <string>

static int pools_created, pools_destroyed, created, destroyed, queried;
static int pool_result = 17, create_result = 7, lookup_result;
static bool pool_live, resolver_live;
int32_t sceNetPoolCreate(const char *name, int32_t size, int32_t flags) {
    assert(std::strcmp(name, "godot-dns") == 0 && size == 16 * 1024 && flags == 0 && !pool_live);
    ++pools_created;
    pool_live = pool_result >= 0;
    return pool_result;
}
void sceNetPoolDestroy(int32_t pool) {
    assert(pool == 17 && pool_live && !resolver_live);
    pool_live = false; ++pools_destroyed;
}
OrbisNetId sceNetResolverCreate(const char *name, int32_t mem, int32_t flags) {
    assert(std::strcmp(name, "godot-dns") == 0 && mem == 17 && flags == 0 && pool_live);
    ++created; resolver_live = create_result >= 0;
    return create_result;
}
int32_t sceNetResolverStartNtoa(OrbisNetId id, const char *host, OrbisNetInAddr *addr, int32_t timeout, int32_t retry, int32_t flags) {
    assert(id == 7 && std::strcmp(host, "api.beatsaver.com") == 0 && pool_live && resolver_live);
    assert(timeout == 2000000 && retry == 1 && flags == 0);
    const unsigned char bytes[] = {203, 0, 113, 42};
    std::memcpy(addr, bytes, 4); ++queried; return lookup_result;
}
int32_t sceNetResolverDestroy(OrbisNetId id) {
    assert(id == 7 && resolver_live && pool_live);
    resolver_live = false; ++destroyed; return 0;
}
int main() {
    unsigned char output[] = {9, 9, 9, 9};
    assert(ps4_resolve_ipv4(nullptr, output) != 0 && ps4_resolve_ipv4("", output) != 0);
    assert(ps4_resolve_ipv4(std::string(254, 'a').c_str(), output) != 0);
    assert(ps4_resolve_ipv4("api.beatsaver.com", nullptr) != 0 && pools_created == 0);
    pool_result = -12;
    assert(ps4_resolve_ipv4("api.beatsaver.com", output) == -12);
    assert(created == 0 && pools_destroyed == 0);
    pool_result = 17; create_result = -22;
    assert(ps4_resolve_ipv4("api.beatsaver.com", output) == -22);
    assert(destroyed == 0 && queried == 0 && pools_destroyed == 1);
    create_result = 7; lookup_result = -33;
    assert(ps4_resolve_ipv4("api.beatsaver.com", output) == -33);
    assert(destroyed == 1 && output[0] == 9 && pools_destroyed == 2);
    lookup_result = 0;
    assert(ps4_resolve_ipv4("api.beatsaver.com", output) == 0);
    assert(destroyed == 2 && queried == 2 && pools_destroyed == 3);
    const unsigned char expected[] = {203, 0, 113, 42};
    assert(std::memcmp(output, expected, 4) == 0 && !pool_live && !resolver_live);
    std::puts("PASS: native DNS requires a live pool; bounded lookup, native errors, resolver-before-pool cleanup and unchanged output on failure");
}
