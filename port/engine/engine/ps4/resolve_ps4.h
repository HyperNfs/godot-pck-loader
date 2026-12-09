// SPDX-License-Identifier: MIT
#pragma once
#include <orbis/Net.h>
#include <cstring>

// Return the native error so failed console lookups are diagnosable.
inline int ps4_resolve_ipv4(const char *hostname, unsigned char *output) {
	if (!hostname || !*hostname || !output || std::strlen(hostname) > 253) {
		return -1;
	}
	const int pool = sceNetPoolCreate("godot-dns", 16 * 1024, 0);
	if (pool < 0) {
		return pool;
	}
	const OrbisNetId resolver = sceNetResolverCreate("godot-dns", pool, 0);
	if (resolver < 0) {
		sceNetPoolDestroy(pool);
		return resolver;
	}
	OrbisNetInAddr address = {};
	const int rc = sceNetResolverStartNtoa(resolver, hostname, &address, 2000000, 1, 0);
	sceNetResolverDestroy(resolver);
	sceNetPoolDestroy(pool);
	if (rc == 0) {
		std::memcpy(output, &address, 4);
	}
	return rc;
}
