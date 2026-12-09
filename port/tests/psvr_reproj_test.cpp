// Include the implementation so mocks can check the private ABI and ownership transitions.
#include "../engine/ps4/psvr/reproj.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

static const char *missing;
static int allocation, fail_allocation, mapping, fail_mapping;
static int initialize_rc, buffers_rc, stop_rc, unset_rc, finalize_rc, unmap_rc, release_rc;
static int create_rc, add_rc, event_rc, delete_rc, stereo_rc, stereo_calls;
static bool service_initialized, service_buffers, queue_live;
static uint64_t query_size = 0x4000, query_align = 0x4000;
static std::map<off_t, size_t> live;
static std::set<off_t> mapped;
static std::vector<std::string> calls;
void log_printf(const char *, ...) {}
static uint64_t size_query() { return query_size; }
static uint64_t align_query() { return query_align; }
static int initialize(const ReprojInitParam *p, uint32_t, void *) {
    calls.push_back("initialize");
    assert(p->onion && p->garlic && !service_initialized);
    if (!initialize_rc) service_initialized = true;
    return initialize_rc;
}
static int set_buffers(int video, int a, int b, void *) {
    calls.push_back("set");
    assert(service_initialized && video == 5 && a == 8 && b == 9);
    if (!buffers_rc) service_buffers = true;
    return buffers_rc;
}
static int stop() { calls.push_back("stop"); assert(service_buffers); return stop_rc; }
static int unset() {
    calls.push_back("unset"); assert(service_buffers);
    if (!unset_rc) service_buffers = false;
    return unset_rc;
}
static int finalize() {
    calls.push_back("finalize"); assert(service_initialized && !service_buffers);
    if (!finalize_rc) service_initialized = false;
    return finalize_rc;
}
static int start_2d(const Reproj2dParam *, uint64_t, void *) { return 0; }
static int start_stereo(const ReprojStereoParam *p, const ReprojPose *pose, uint64_t, void *) {
    assert(p->left && p->right && pose && *(uint64_t *)p->label == 1);
    assert(p->fov_left[0] == 0.5f && p->fov_right[0] == 0.5f);
    ++stereo_calls;
    return stereo_rc;
}
static int set_event(OrbisKernelEqueue queue, int) { assert(queue_live && queue == 9); return event_rc; }
extern "C" int sceKernelDlsym(int module, const char *name, void **fn) {
    assert(module == 1);
    *fn = nullptr;
    if (missing && !strcmp(missing, name)) return -1;
#define SYMBOL(symbol, function) if (!strcmp(name, "sceHmdReprojection" symbol)) { *fn = (void *)function; return 0; }
    SYMBOL("QueryOnionBuffSize", size_query)
    SYMBOL("QueryGarlicBuffSize", size_query)
    SYMBOL("QueryOnionBuffAlign", align_query)
    SYMBOL("QueryGarlicBuffAlign", align_query)
    SYMBOL("Initialize", initialize)
    SYMBOL("SetDisplayBuffers", set_buffers)
    SYMBOL("Start2dVr", start_2d)
    SYMBOL("Start", start_stereo)
    SYMBOL("Stop", stop)
    SYMBOL("UnsetDisplayBuffers", unset)
    SYMBOL("Finalize", finalize)
    SYMBOL("SetUserEventStart", set_event)
#undef SYMBOL
    return -1;
}
extern "C" size_t sceKernelGetDirectMemorySize() { return 0x10000000; }
extern "C" int sceKernelAllocateDirectMemory(off_t, off_t, size_t size, size_t align, int32_t, off_t *phys) {
    if (++allocation == fail_allocation) return -1;
    assert(size && size % align == 0);
    *phys = (off_t)(uintptr_t)malloc(size);
    assert(*phys);
    live[*phys] = size;
    return 0;
}
extern "C" int sceKernelMapDirectMemory(void **ptr, size_t size, int32_t, int32_t, off_t phys, size_t) {
    assert(live.at(phys) == size);
    if (++mapping == fail_mapping) return -1;
    *ptr = (void *)(uintptr_t)phys;
    mapped.insert(phys);
    return 0;
}
extern "C" int sceKernelMunmap(void *ptr, size_t size) {
    assert(!service_initialized && !service_buffers);
    off_t phys = (off_t)(uintptr_t)ptr;
    assert(live.at(phys) == size && mapped.count(phys));
    if (unmap_rc) return unmap_rc;
    mapped.erase(phys);
    calls.push_back("unmap");
    return 0;
}
extern "C" int sceKernelReleaseDirectMemory(off_t phys, size_t size) {
    assert(!service_initialized && !service_buffers);
    assert(live.at(phys) == size && !mapped.count(phys));
    calls.push_back("release");
    if (release_rc) return release_rc;
    free((void *)(uintptr_t)phys);
    live.erase(phys);
    return 0;
}
extern "C" int sceKernelCreateEqueue(OrbisKernelEqueue *queue, const char *) {
    if (create_rc) return create_rc;
    assert(!queue_live);
    queue_live = true; *queue = 9; return 0;
}
extern "C" int sceKernelDeleteEqueue(OrbisKernelEqueue queue) {
    assert(queue_live && queue == 9);
    if (delete_rc) return delete_rc;
    queue_live = false; calls.push_back("delete"); return 0;
}
extern "C" int sceKernelAddUserEventEdge(OrbisKernelEqueue, int) { return add_rc; }
extern "C" int sceKernelWaitEqueue(OrbisKernelEqueue, OrbisKernelEvent *, int32_t, int32_t *count, OrbisKernelUseconds *) {
    assert(queue_live); *count = 1; return 0;
}
static void clean() {
    assert(reproj_stop());
    assert(reproj_stop());
    assert(live.empty() && mapped.empty() && !service_initialized && !service_buffers && !queue_live && !reproj_active());
    allocation = mapping = 0;
    calls.clear();
}
int main() {
    GnmTexture bgra{};
    const void *base = reinterpret_cast<const void *>(uintptr_t(0x10000000));
    gnm_texture_linear_bgra(&bgra, base, 960, 1080, 960);
    assert(bgra.dw[0] == 0x100000);
    assert(bgra.dw[2] == (959u | (1079u << 14)));
    assert((bgra.dw[3] & 0xfff) == (6u | (5u << 3) | (4u << 6) | (1u << 9)));
    assert(bgra.dw[4] == (959u << 13));
    clean();
    assert(!reproj_start(-1, 5, 8));
    assert(!reproj_start(1, -1, 8));
    assert(!reproj_start(1, 5, -1));
    assert(!reproj_start(1, 5, INT_MAX));
    assert(!reproj_enable_frame_event(1));
    const char *required[] = {"QueryOnionBuffSize", "QueryOnionBuffAlign", "QueryGarlicBuffSize", "QueryGarlicBuffAlign",
        "Initialize", "SetDisplayBuffers", "Start2dVr", "Start", "Stop", "UnsetDisplayBuffers", "Finalize"};
    for (auto name : required) {
        std::string symbol = std::string("sceHmdReprojection") + name;
        missing = symbol.c_str();
        assert(!reproj_start(1, 5, 8)); clean();
    }
    missing = nullptr;
    for (int i = 1; i <= 2; ++i) {
        fail_allocation = i;
        assert(!reproj_start(1, 5, 8)); clean();
        fail_allocation = 0; fail_mapping = i;
        assert(!reproj_start(1, 5, 8)); clean();
        fail_mapping = 0;
    }
    query_size = 0;
    assert(!reproj_start(1, 5, 8)); clean();
    query_size = SIZE_MAX;
    assert(!reproj_start(1, 5, 8)); clean();
    query_size = 0x4000; query_align = 3;
    assert(!reproj_start(1, 5, 8)); clean();
    query_align = 0x4000;
    initialize_rc = -1;
    assert(!reproj_start(1, 5, 8)); clean();
    initialize_rc = 0; buffers_rc = -1;
    assert(!reproj_start(1, 5, 8)); clean();
    // Failed startup rollback must also retain memory if finalize fails.
    finalize_rc = -1;
    assert(!reproj_start(1, 5, 8));
    assert(live.size() == 2 && service_initialized);
    assert(!reproj_start(1, 5, 8));
    finalize_rc = buffers_rc = 0; clean();

    assert(reproj_start(1, 5, 8));
    assert(reproj_active() && !reproj_start(1, 5, 8));
    assert(reproj_enable_frame_event(1));
    assert(!reproj_enable_frame_event(1) && reproj_wait_frame(100));
    calls.clear();
    stop_rc = -1;
    assert(!reproj_stop() && live.size() == 2 && reproj_active());
    assert(calls == std::vector<std::string>{"stop"});
    stop_rc = 0; unset_rc = -1; calls.clear();
    assert(!reproj_stop() && live.size() == 2 && !reproj_active());
    assert((calls == std::vector<std::string>{"stop", "unset"}));
    unset_rc = 0; finalize_rc = -1; calls.clear();
    assert(!reproj_stop() && live.size() == 2);
    assert((calls == std::vector<std::string>{"unset", "finalize"}));
    finalize_rc = 0; delete_rc = -1;
    assert(!reproj_stop() && live.size() == 2 && queue_live);
    assert(!reproj_wait_frame(100));
    delete_rc = 0; unmap_rc = -1;
    assert(!reproj_stop() && mapped.size() == 2 && !queue_live);
    unmap_rc = 0; release_rc = -1;
    assert(!reproj_stop() && live.size() == 2 && mapped.empty());
    assert(!reproj_start(1, 5, 8));
    release_rc = 0; clean();

    for (int *failure : {&create_rc, &add_rc, &event_rc}) {
        assert(reproj_start(1, 5, 8));
        *failure = -1;
        assert(!reproj_enable_frame_event(1));
        assert(!reproj_wait_frame(100));
        *failure = 0; clean();
    }
    assert(reproj_start(1, 5, 8));
    add_rc = delete_rc = -1;
    assert(!reproj_enable_frame_event(1) && queue_live);
    assert(!reproj_stop() && live.size() == 2);
    add_rc = delete_rc = 0; clean();
    assert(reproj_start(1, 5, 8));
    GnmTexture texture{};
    ReprojPose pose{};
    float uv[4] = {0.5f, 0.5f, 0.5f, 0.5f};
    alignas(8) uint64_t label = 0;
    alignas(8) uint8_t unaligned[16]{};
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, &pose, (uint64_t *)(unaligned + 1)) == -1);
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, &pose, nullptr) == -1);
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, nullptr, &label) == -1 && label == 0);
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, &pose, &label) == 0 && label == 1);
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, &pose, &label) == -1 && stereo_calls == 1);
    label = 0; // Simulate normal SDK retirement; not app reuse of a busy image.
    stereo_rc = -7;
    assert(reproj_submit_stereo(&texture, &texture, uv, uv, &pose, &label) == -7 && label == 1);
    assert(stereo_calls == 2); // Failure retains input ownership until SDK shutdown.
    stereo_rc = 0; clean();
    puts("PASS: reprojection ownership, retirement labels, startup rollback, retryable teardown and frame-event cleanup");
}
