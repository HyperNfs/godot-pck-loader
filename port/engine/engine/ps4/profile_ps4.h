// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>

// Only a successful persistent local-user lookup may select a writable profile.
inline bool ps4_profile_id(int result, int32_t user, char (&output)[9]) {
	if (result != 0 || user <= 0) {
		return false;
	}
	snprintf(output, sizeof(output), "%08x", static_cast<uint32_t>(user));
	return true;
}
