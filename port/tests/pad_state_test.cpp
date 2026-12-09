// Host check: clang++ -std=c++17 -idirafter "$OO_PS4_TOOLCHAIN/include" pad_state_test.cpp -o <private-cache>/pad-test
#include "../engine/ps4/pad_state_ps4.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
	static_assert(sizeof(OrbisPadData) == 120, "Unexpected SDK Pad layout");
	assert(ps4_stick_axis(0) == -1.0f);
	assert(ps4_stick_axis(128) == 0.0f);
	assert(ps4_stick_axis(255) == 1.0f);
	assert(ps4_trigger_axis(0) == -1.0f);
	assert(ps4_trigger_axis(255) == 1.0f);
	for (int i = 0; i < 256; i++) {
		const float stick = ps4_stick_axis(i);
		const float trigger = ps4_trigger_axis(i);
		assert(std::isfinite(stick) && stick >= -1.0f && stick <= 1.0f);
		assert(std::isfinite(trigger) && trigger >= -1.0f && trigger <= 1.0f);
		assert(std::fabs((0.5f + trigger / 2.0f) - i / 255.0f) < 0.000001f);
		if (i > 0) {
			assert(stick > ps4_stick_axis(i - 1));
			assert(trigger > ps4_trigger_axis(i - 1));
		}
	}
	assert(sizeof(PS4_PAD_BUTTON_MASKS) / sizeof(uint32_t) == 21);
	assert(PS4_PAD_BUTTON_MASKS[0] == ORBIS_PAD_BUTTON_CROSS);
	assert(PS4_PAD_BUTTON_MASKS[1] == ORBIS_PAD_BUTTON_CIRCLE);
	assert(PS4_PAD_BUTTON_MASKS[2] == ORBIS_PAD_BUTTON_SQUARE);
	assert(PS4_PAD_BUTTON_MASKS[3] == ORBIS_PAD_BUTTON_TRIANGLE);
	assert(PS4_PAD_BUTTON_MASKS[6] == ORBIS_PAD_BUTTON_OPTIONS);
	assert(PS4_PAD_BUTTON_MASKS[11] == ORBIS_PAD_BUTTON_UP);
	assert(PS4_PAD_BUTTON_MASKS[12] == ORBIS_PAD_BUTTON_DOWN);
	assert(PS4_PAD_BUTTON_MASKS[13] == ORBIS_PAD_BUTTON_LEFT);
	assert(PS4_PAD_BUTTON_MASKS[14] == ORBIS_PAD_BUTTON_RIGHT);
	assert(PS4_PAD_BUTTON_MASKS[20] == ORBIS_PAD_BUTTON_TOUCH_PAD);
	uint32_t seen = 0;
	for (uint32_t mask : PS4_PAD_BUTTON_MASKS) {
		assert((seen & mask) == 0);
		seen |= mask;
	}
	assert((seen & ORBIS_PAD_BUTTON_L2) == 0 && (seen & ORBIS_PAD_BUTTON_R2) == 0);
	puts("PS4 pad state PASS: SDK layout, face/D-pad/Options/touch click mapping, all256stick/trigger values and trigger remapping");
}
