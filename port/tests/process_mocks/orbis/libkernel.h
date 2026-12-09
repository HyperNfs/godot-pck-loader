// Test-only native logging/sleep API. Deliberately omits the refused exit APIs.
#pragma once
#include <cstdint>
extern "C" {
int32_t sceKernelDebugOutText(int32_t, const char *, ...);
int32_t sceKernelUsleep(unsigned int);
}
