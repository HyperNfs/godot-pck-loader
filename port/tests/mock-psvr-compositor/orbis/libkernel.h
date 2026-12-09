#pragma once
#include "../../mock-psvr-reproj/orbis/libkernel.h"
extern "C" {
uint64_t sceKernelGetProcessTime(void);
int32_t sceKernelUsleep(uint32_t);
}
