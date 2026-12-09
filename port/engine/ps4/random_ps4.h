// SPDX-License-Identifier: MIT
#ifndef RANDOM_PS4_H
#define RANDOM_PS4_H

#include <stddef.h>
#include <stdint.h>

// SDK v0.5.4 has a void placeholder declaration; the native ABI takes a buffer/size.
extern "C" int32_t sceRandomGetRandomNumber(uint8_t *p_buffer, size_t p_size);

inline bool ps4_fill_entropy(uint8_t *p_buffer, int p_size) {
	if (p_size < 0 || (!p_buffer && p_size != 0)) {
		return false;
	}
	while (p_size > 0) {
		// libSceRandom accepts at most 64 bytes per request.
		const int chunk = p_size > 64 ? 64 : p_size;
		if (sceRandomGetRandomNumber(p_buffer, static_cast<size_t>(chunk)) != 0) {
			return false; // Never fall back to a PRNG or to musl's unimplemented getrandom.
		}
		p_buffer += chunk;
		p_size -= chunk;
	}
	return true;
}

#endif
