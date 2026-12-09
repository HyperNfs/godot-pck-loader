#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#define ORBIS_KERNEL_WC_GARLIC 3
size_t sceKernelGetDirectMemorySize(void);
int sceKernelAllocateDirectMemory(off_t, off_t, size_t, size_t, int32_t, off_t *);
int sceKernelMapDirectMemory(void **, size_t, int32_t, int32_t, off_t, size_t);
int sceKernelReleaseDirectMemory(off_t, size_t);
int sceKernelUsleep(uint32_t);
