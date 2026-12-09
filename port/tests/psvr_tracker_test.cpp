// Exercise the actual tracker owner and camera; SDK calls and thread creation are mocked.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <pthread.h>

static int thread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
static int thread_join(pthread_t, void **);
#define pthread_create thread_create
#define pthread_join thread_join
#include "../engine/ps4/psvr/tracker.cpp"
#undef pthread_create
#undef pthread_join

static std::string failure, missing;
static int allocation_number, fail_allocation, unmaps, closes, stops, terms, joins;
static uint64_t requested_time;
static unsigned worker_iterations, processed_frames, motion_calls[TRACKER_DEVICE_MOVE + 1];
struct Allocation { size_t size; void *ptr = nullptr; bool mapped = false; };
static std::map<off_t, Allocation> allocations;
static off_t next_physical = 0x100000;
static bool fails(const char *operation) { return failure == operation; }
void log_printf(const char *, ...) {}
static int thread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *) { return fails("thread") ? -1 : 0; }
static int thread_join(pthread_t, void **) { ++joins; return fails("join") ? -1 : 0; }

static int camera_open(int32_t user, int32_t, int32_t, void *) { assert(user == 0xff); return fails("open") ? -1 : 5; }
static int camera_config(int32_t handle, void *param) {
    assert(handle == 5);
    const uint32_t size = *(uint32_t *)param;
    return fails(size == 0x68 ? "config" : size == 0x10 ? "sync" : "start") ? -1 : 0;
}
static int camera_close(int32_t handle) { assert(handle == 5); ++closes; return fails("close") ? -1 : 0; }
static int camera_stop_sdk(int32_t handle) { assert(handle == 5); ++stops; return fails("stop") ? -1 : 0; }
static int attached(int) { return fails("attached") ? 0 : 1; }
static int camera_frame(int32_t handle, void *) {
    assert(handle == 5);
    if (++worker_iterations == 3) g_stop = true;
    return fails("frame") ? -1 : 0;
}
static int update_motion(const UpdateMotionSensorDataParam *p) {
    assert(p->size == sizeof(*p) && p->device_type <= TRACKER_DEVICE_MOVE);
    ++motion_calls[p->device_type];
    return fails("motion") ? -1 : 0;
}
static int gpu_submit(const GpuSubmitParam *p) {
    assert(p->size == sizeof(*p));
    return fails("duplicate") ? (int32_t)0x81260811 : fails("submit") ? -1 : 0;
}
static int gpu_wait(const SmallParam *p) {
    assert(p->size == sizeof(*p)); return fails("wait") ? -1 : 0;
}
static int cpu_process(const SmallParam *p) {
    assert(p->size == sizeof(*p)); ++processed_frames; return fails("cpu") ? -1 : 0;
}
static int query(const QueryMemoryParam *p, QueryMemoryResult *r) {
    assert(p->size == sizeof(*p) && p->profile == PROFILE_000);
    if (fails("query")) return -1;
    r->onion_size = r->garlic_size = r->work_size = 0x1000;
    r->onion_alignment = r->garlic_alignment = r->work_alignment = fails("alignment") ? 3 : 0x1000;
    return 0;
}
static int init(const InitParam *p) {
    assert(p->size == sizeof(*p) && p->onion && p->garlic && p->work);
    assert(*(char *)p->onion == 0 && *(char *)p->garlic == 0 && *(char *)p->work == 0);
    return fails("init") ? -1 : 0;
}
static int reg(uint32_t type, int32_t handle) {
    assert((type == 0 && handle == 7) || (type >= 1 && type <= 2 && handle >= 20 && handle <= 22));
    return fails("register") ? -1 : 0;
}
static int unreg(int32_t handle) {
    assert(handle == 7 || (handle >= 20 && handle <= 22));
    return fails("unregister") ? -1 : 0;
}
static int get_time(uint64_t *out) { *out = 1000000000; return fails("time") ? -7 : 0; }
static int get_result(const GetResultParam *p, void *out) {
    requested_time = p->prediction_time;
    if (fails("result")) return -9;
    ResultData r{}; r.handle = p->handle; r.timestamp = 1000000000;
    r.status = 1; r.position_quality = r.orientation_quality = 9;
    r.device_pose.qw = 1; r.device_pose.px = 0.5f;
    std::memcpy(out, &r, sizeof(r)); return 0;
}
static int term() { ++terms; return fails("terminate") ? -1 : 0; }
extern "C" int sceKernelDlsym(int module, const char *name, void **fn) {
    assert(module == 1 || module == 2);
    *fn = nullptr;
    if (missing == name) return -1;
#define SYMBOL(symbol, function) if (!std::strcmp(name, symbol)) { *fn = (void *)function; return 0; }
    SYMBOL("sceCameraOpen", camera_open)
    SYMBOL("sceCameraSetConfig", camera_config)
    SYMBOL("sceCameraSetVideoSync", camera_config)
    SYMBOL("sceCameraStart", camera_config)
    SYMBOL("sceCameraGetFrameData", camera_frame)
    SYMBOL("sceCameraStop", camera_stop_sdk)
    SYMBOL("sceCameraClose", camera_close)
    SYMBOL("sceCameraIsAttached", attached)
    SYMBOL("sceVrTrackerQueryMemory", query)
    SYMBOL("sceVrTrackerInit", init)
    SYMBOL("sceVrTrackerRegisterDevice", reg)
    SYMBOL("sceVrTrackerUnregisterDevice", unreg)
    SYMBOL("sceVrTrackerTerm", term)
    SYMBOL("sceVrTrackerUpdateMotionSensorData", update_motion)
    SYMBOL("sceVrTrackerGetResult", get_result)
    SYMBOL("sceVrTrackerGetTime", get_time)
    SYMBOL("sceVrTrackerGpuSubmit", gpu_submit)
    SYMBOL("sceVrTrackerGpuWait", gpu_wait)
    SYMBOL("sceVrTrackerCpuProcess", cpu_process)
    return -1;
#undef SYMBOL
}
extern "C" uint64_t sceKernelGetProcessTime(void) { return 0; }
extern "C" int32_t sceKernelUsleep(uint32_t) { return 0; }
extern "C" size_t sceKernelGetDirectMemorySize(void) { return 1ull << 32; }
extern "C" int sceKernelAllocateDirectMemory(off_t, off_t, size_t size, size_t align, int32_t, off_t *phys) {
    assert(size >= 0x4000 && align >= 0x4000 && !(align & (align - 1)));
    if (++allocation_number == fail_allocation) return -1;
    *phys = next_physical; next_physical += 0x100000;
    allocations.emplace(*phys, Allocation{size});
    return 0;
}
extern "C" int sceKernelMapDirectMemory(void **ptr, size_t size, int32_t, int32_t, off_t phys, size_t) {
    auto &a = allocations.at(phys); assert(a.size == size && !a.ptr);
    if (fails("map")) return -1;
    a.ptr = std::malloc(size); assert(a.ptr); a.mapped = true;
    std::memset(a.ptr, 0xcc, size); *ptr = a.ptr;
    return 0;
}
extern "C" int sceKernelMunmap(void *ptr, size_t size) {
    for (auto &[phys, a] : allocations) {
        if (a.ptr != ptr) continue;
        assert(a.mapped && a.size == size);
        if (fails("unmap")) return -1;
        a.mapped = false; ++unmaps; return 0;
    }
    assert(false); return -1;
}
extern "C" int sceKernelReleaseDirectMemory(off_t phys, size_t size) {
    auto &a = allocations.at(phys); assert(!a.mapped && a.size == size);
    if (fails("release")) return -1;
    std::free(a.ptr); allocations.erase(phys); return 0;
}
static void clean() {
    failure.clear(); missing.clear(); fail_allocation = 0;
    assert(tracker_stop(1, 2) && tracker_stop(1, 2));
    assert(!g_state && !g_thread_started && g_camera.handle < 0 && allocations.empty());
    for (const auto &m : g_memory) assert(!m.ptr && !m.size);
}
int main() {
    CameraState camera;
    assert(camera.handle == -1 && camera_stop(2, &camera));
    for (const char *stage : {"open", "config", "sync", "start"}) {
        failure = stage;
        assert(!camera_start(2, &camera));
        failure.clear();
        assert(camera_stop(2, &camera) && camera.handle == -1);
    }
    assert(camera_start(2, &camera));
    assert(!camera_start(2, &camera) && camera.handle == 5);
    failure = "stop";
    int before = closes;
    assert(!camera_stop(2, &camera) && camera.started && camera.handle == 5 && closes == before);
    failure = "close";
    assert(!camera_stop(2, &camera) && !camera.started && camera.handle == 5);
    before = stops;
    failure.clear();
    assert(camera_stop(2, &camera) && stops == before);

    TrackerState state{};
    assert(!tracker_start(-1, 2, 7, &state));
    assert(!tracker_run_thread());
    for (const char *stage : {"attached", "config", "sync", "start", "query", "alignment", "map", "init", "register"}) {
        clean(); failure = stage;
        assert(!tracker_start(1, 2, 7, &state));
        clean();
    }
    for (int n = 1; n <= 3; ++n) {
        allocation_number = 0; fail_allocation = n;
        assert(!tracker_start(1, 2, 7, &state));
        clean();
    }
    for (const char *stage : {"unregister", "terminate", "stop", "close", "unmap", "release"}) {
        assert(tracker_start(1, 2, 7, &state));
        assert(!tracker_start(1, 2, 7, &state) && state.initialized && state.hmd_registered);
        failure = stage;
        assert(!tracker_stop(1, 2) && g_state == &state && !allocations.empty());
        assert(!tracker_start(1, 2, 7, &state) && !tracker_run_thread());
        before = unmaps;
        clean();
        if (!std::strcmp(stage, "release")) assert(unmaps == before);
    }
    for (const char *symbol : {"sceVrTrackerUnregisterDevice", "sceVrTrackerTerm", "sceCameraStop", "sceCameraClose"}) {
        assert(tracker_start(1, 2, 7, &state)); missing = symbol;
        assert(!tracker_stop(1, 2) && g_state == &state && !allocations.empty());
        clean();
    }
    assert(tracker_start(1, 2, 7, &state));
    failure = "thread"; assert(!tracker_run_thread());
    failure.clear(); assert(tracker_run_thread() && !tracker_run_thread());
    failure = "join"; before = terms;
    assert(!tracker_stop(1, 2) && g_thread_started && state.initialized && terms == before);
    clean();
    assert(joins >= 2);

    for (const char *stage : {"fresh", "duplicate", "frame", "submit", "wait", "cpu", "motion"}) {
        assert(tracker_start(1, 2, 7, &state));
        worker_iterations = processed_frames = 0;
        std::memset(motion_calls, 0, sizeof(motion_calls));
        failure = stage;
        tracker_thread(nullptr);
        assert(worker_iterations == 3);
        for (unsigned count : motion_calls) assert(count == 3);
        assert(processed_frames == ((fails("fresh") || fails("cpu") || fails("motion")) ? 3u : 0u));
        clean();
    }

    assert(tracker_start(1, 2, 7, &state));
    tracker_set_main_user(5);
    TrackedDevice a{}, b{}, c{};
    assert(tracker_register_device(&a, TRACKER_DEVICE_MOVE, 20, 5));
    assert(tracker_register_device(&b, TRACKER_DEVICE_MOVE, 21, 5));
    assert(!tracker_register_device(&a, TRACKER_DEVICE_MOVE, 20, 5) && a.registered);
    assert(!tracker_register_device(&c, TRACKER_DEVICE_MOVE, 22, 5));
    tracker_update_device(&a); assert(a.last_rc == 0 && a.has_position && a.has_orientation);
    assert(requested_time == 1000008333 && g_tracker_head_prediction_us == 0);
    for (uint32_t lead : {0u, 8333u, 16667u, UINT32_MAX}) {
        g_tracker_controller_prediction_us = lead;
        tracker_update_device(&a);
        assert(requested_time == 1000000000ull + (lead > 16667 ? 16667 : lead));
    }
    g_tracker_controller_prediction_us = 8333;
    failure = "time"; tracker_update_device(&a); assert(a.last_rc == -7);
    failure = "result"; tracker_update_device(&a); assert(a.last_rc == -9);
    failure = "unregister"; before = terms;
    assert(!tracker_unregister_device(&a) && a.registered);
    assert(!tracker_stop(1, 2) && terms == before && state.initialized && a.registered && b.registered);
    missing = "sceVrTrackerUnregisterDevice";
    assert(!tracker_unregister_device(&a) && a.registered);
    clean(); assert(!a.registered && !b.registered && !a.has_position);
    for (auto *d : g_controllers) assert(!d);

    assert(tracker_start(1, 2, 7, &state));
    assert(tracker_register_device(&a, TRACKER_DEVICE_MOVE, 20, 5));
    assert(tracker_register_device(&b, TRACKER_DEVICE_DUALSHOCK4, 21, 6));
    failure = "unregister";
    assert(!tracker_register_device(&c, TRACKER_DEVICE_MOVE, 22, 5) && b.registered && !c.registered);
    failure.clear(); assert(tracker_register_device(&c, TRACKER_DEVICE_MOVE, 22, 5) && !b.registered);
    clean(); assert(!a.registered && !c.registered);
    puts("PASS: camera/tracker rollback, per-iteration IMU feed through fresh/duplicate/error frames, controller priority, prediction and retained ownership");
}
