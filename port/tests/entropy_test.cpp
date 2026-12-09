// SPDX-License-Identifier: MIT
// Host-only contract test: mocks the system API; it does not test real PS4 randomness.
#include "random_ps4.h"
#include <assert.h>
#include <string.h>

static int calls = 0;
static int fail_on_call = 0;
static size_t lengths[4];

extern "C" int32_t sceRandomGetRandomNumber(uint8_t *buffer, size_t size) {
	assert(size > 0 && size <= 64);
	lengths[calls++] = size;
	if (calls == fail_on_call) {
		return -1;
	}
	memset(buffer, 0xA5, size);
	return 0;
}

int main() {
	assert(ps4_fill_entropy(nullptr, 0));
	assert(!ps4_fill_entropy(nullptr, 1));
	uint8_t guarded[131];
	memset(guarded, 0xCC, sizeof(guarded));
	assert(!ps4_fill_entropy(guarded, -1));
	assert(calls == 0);
	assert(ps4_fill_entropy(guarded + 1, 129));
	assert(calls == 3 && lengths[0] == 64 && lengths[1] == 64 && lengths[2] == 1);
	assert(guarded[0] == 0xCC && guarded[130] == 0xCC);
	for (int i = 1; i <= 129; i++) {
		assert(guarded[i] == 0xA5);
	}
	calls = 0;
	fail_on_call = 2;
	memset(guarded, 0xCC, sizeof(guarded));
	assert(!ps4_fill_entropy(guarded + 1, 129));
	assert(calls == 2);
	for (int i = 65; i < 131; i++) {
		assert(guarded[i] == 0xCC); // No writes or fallback after the failed native call.
	}
}
