#pragma once
#include <cstdint>
using OrbisNetId = int32_t;
struct OrbisNetInAddr { uint32_t address; };
int32_t sceNetPoolCreate(const char *, int32_t, int32_t);
void sceNetPoolDestroy(int32_t);
OrbisNetId sceNetResolverCreate(const char *, int32_t, int32_t);
int32_t sceNetResolverStartNtoa(OrbisNetId, const char *, OrbisNetInAddr *, int32_t, int32_t, int32_t);
int32_t sceNetResolverDestroy(OrbisNetId);
