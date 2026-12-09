// Test-only GPU suspend checkpoint, not an implementation of the native API.
#pragma once
#include <cstdint>
extern "C" int32_t sceGnmSubmitDone(void);
