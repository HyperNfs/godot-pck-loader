#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
typedef uint64_t OrbisKernelEqueue;
typedef uint32_t OrbisKernelUseconds;
struct OrbisKernelEvent { uint64_t ident; };
extern "C" {
int sceKernelDlsym(int, const char *, void **);
size_t sceKernelGetDirectMemorySize(void);
int sceKernelAllocateDirectMemory(off_t, off_t, size_t, size_t, int32_t, off_t *);
int sceKernelMapDirectMemory(void **, size_t, int32_t, int32_t, off_t, size_t);
int sceKernelMunmap(void *, size_t);
int sceKernelReleaseDirectMemory(off_t, size_t);
int sceKernelCreateEqueue(OrbisKernelEqueue *, const char *);
int sceKernelDeleteEqueue(OrbisKernelEqueue);
int sceKernelAddUserEventEdge(OrbisKernelEqueue, int);
int sceKernelWaitEqueue(OrbisKernelEqueue, OrbisKernelEvent *, int32_t, int32_t *, OrbisKernelUseconds *);
}
