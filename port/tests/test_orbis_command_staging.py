"""Run the actual pure-C Mesa flattener without console/GPU dependencies."""
from pathlib import Path
import re
import subprocess
import tempfile

source = (Path.home() / "ps4-godot-port-research/mesa-ps4/src/amd/common/ac_orbis_drm.c").read_text()

def function(name):
    begin = source.index("static ", source.rfind("\nstatic ", 0, source.index("\n" + name + "(")))
    return source[begin:source.index("\n}\n", begin) + 3]

parts = "\n".join(function(name) for name in (
    "orbis_emit_eop", "orbis_copy_ib", "orbis_build_flat", "orbis_selftest_flatten"
))
macros = dict(re.findall(r"^#define (ORBIS_\w+)([^\n]*)$", source, re.M))
needed = (set(re.findall(r"\bORBIS_[A-Z0-9_]+\b", parts)) | {"ORBIS_FENCE_CB_BYTES", "ORBIS_ARENA_PRIVATE"}) & macros.keys()
while True:
    dependencies = set(re.findall(r"\bORBIS_[A-Z0-9_]+\b", " ".join(macros[n] for n in needed)))
    if dependencies <= needed:
        break
    needed |= dependencies
# Exercise the actual hang-counter statements as well, not a second predicate.
start = source.index("      if (label == last_label", source.index("ac_drm_cs_submit_raw2("))
progress = source[start:source.index("      if (stall >= 4", start)]
program = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
static uint64_t orbis_va_base, orbis_va_end;
static volatile uint32_t *orbis_progress_word, *orbis_retired_word, *orbis_drain_word;
static unsigned errors;
#define mesa_loge(...) do { ++errors; fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#define mesa_logw(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#define mesa_logi(...) do { printf(__VA_ARGS__); putchar('\n'); } while (0)
static unsigned orbis_progress_marks(void) { return 0; }
static unsigned orbis_progress_from(void) { return 0; }
static unsigned orbis_progress_to(void) { return 0; }
static bool orbis_progress_eop(void) { return false; }
static bool orbis_trace(void) { return false; }
'''
program += "\n".join("#define " + name + macros[name] for name in sorted(needed)) + "\n" + parts
program += "\nstatic unsigned stalls(uint64_t queued, uint32_t label, uint32_t last_label) { unsigned stall = 3; (void)queued;\n" + progress + "return stall; }\n"
program += r'''
int main(void) {
    orbis_selftest_flatten();
    assert(errors == 0);
    // Rejected submissions do NOT imply an unfinished GPU submission.
    assert(stalls(23, 23, 23) == 0);
    assert(stalls(24, 23, 23) == 4);
    assert(stalls(24, 23, 22) == 0);
    assert(ORBIS_FENCE_CB_BYTES > 2 * 1024 * 1024);
    assert(ORBIS_FENCE_CB_BYTES % 256 == 0);
    assert(ORBIS_FENCE_CB_BYTES / 4 < (1u << 20)); // gfx7 IB_SIZE is 20 bits.
    assert(ORBIS_ARENA_PRIVATE % 16384 == 0);
    assert(ORBIS_ARENA_PRIVATE >= 16384ull + ORBIS_FENCE_CB_SLOTS * ORBIS_FENCE_CB_BYTES);
    // Native refusal had 64 preamble dwords and a 16504-dword chained chunk.
    enum { links = 36, payload = 16500, stride = payload + 4 };
    uint32_t *chain = calloc(links * stride, 4);
    uint32_t capacity = ORBIS_FENCE_CB_BYTES / 4;
    uint32_t *allocation = calloc(capacity + 2, 4), *out = allocation + 1;
    assert(chain && allocation);
    allocation[0] = allocation[capacity + 1] = 0x12345678;
    // Bionic may tag malloc's top byte; PM4 carries 48-bit addresses, as on PS4.
    orbis_va_base = (uintptr_t)chain & UINT64_C(0x0000ffffffffffff);
    orbis_va_end = orbis_va_base + links * stride * 4;
    for (unsigned j = 0; j < links; ++j) {
        uint32_t *p = chain + j * stride;
        for (unsigned i = 0; i < payload; i += 3) {
            p[i] = ORBIS_PM4_TYPE3(0x10, 2);
            p[i + 1] = j; p[i + 2] = i;
        }
        if (j + 1 < links) {
            uint64_t target = (uintptr_t)(p + stride);
            p[payload] = ORBIS_PM4_TYPE3(0x3f, 3);
            p[payload + 1] = target;
            p[payload + 2] = target >> 32;
            p[payload + 3] = (1u << 20) | ((j + 2 == links) ? payload : stride);
        }
    }
    uint32_t preamble[64] = {ORBIS_PM4_TYPE3(0x10, 63)};
    uint32_t postamble[3] = {ORBIS_PM4_TYPE3(0x10, 2), 0xcafe, 0xbabe};
    void *chunks[] = {preamble, chain, postamble};
    uint32_t sizes[] = {sizeof(preamble), stride * 4, sizeof(postamble)};
    assert(orbis_build_flat(out, 2 * 1024 * 1024 / 4, chunks, sizes, 3, 1, 32) == NULL);
    assert(errors == 1); // Reproduce the OLD staging rejection, without any GPU.
    uint32_t *end = orbis_build_flat(out, capacity, chunks, sizes, 3, 1, 32);
    assert(end && (size_t)(end - out) == 64 + links * payload + 3);
    assert(errors == 1);
    assert(end[-2] == 0xcafe && end[-1] == 0xbabe);
    assert(out[64 + (links - 1) * payload + 1] == links - 1);
    // Two such legitimate chunks exceed even the NEW hardware-bounded slot.
    void *too_big[] = {preamble, chain, chain, postamble};
    uint32_t too_big_sizes[] = {sizeof(preamble), stride * 4, stride * 4, sizeof(postamble)};
    assert(orbis_build_flat(out, capacity, too_big, too_big_sizes, 4, 1, 32) == NULL);
    assert(errors == 2);
    // A too-small destination STILL refuses; no bounds/fence protections removed.
    assert(orbis_build_flat(out, 64, chunks, sizes, 3, 1, 32) == NULL);
    assert(allocation[0] == 0x12345678 && allocation[capacity + 1] == 0x12345678);
    free(allocation); free(chain);
    puts("PASS: actual chained flattener exceeds old 2MiB, fits new bounded slots; guard canaries, IB_SIZE limit and rejected-submit diagnosis");
}
'''
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory)
    (path / "test.c").write_text(program)
    subprocess.run(["clang", "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined", str(path / "test.c"), "-o", str(path / "test")], check=True)
    subprocess.run([str(path / "test")], check=True)
