// SPDX-License-Identifier: MIT
#ifndef PAD_STATE_PS4_H
#define PAD_STATE_PS4_H

#include <orbis/_types/pad.h>

// Godot/SDL button order, not the native bit positions. Share/PS are OS-reserved.
static constexpr uint32_t PS4_PAD_BUTTON_MASKS[] = {
	ORBIS_PAD_BUTTON_CROSS, ORBIS_PAD_BUTTON_CIRCLE, ORBIS_PAD_BUTTON_SQUARE,
	ORBIS_PAD_BUTTON_TRIANGLE, 0, 0, ORBIS_PAD_BUTTON_OPTIONS,
	ORBIS_PAD_BUTTON_L3, ORBIS_PAD_BUTTON_R3, ORBIS_PAD_BUTTON_L1,
	ORBIS_PAD_BUTTON_R1, ORBIS_PAD_BUTTON_UP, ORBIS_PAD_BUTTON_DOWN,
	ORBIS_PAD_BUTTON_LEFT, ORBIS_PAD_BUTTON_RIGHT, 0, 0, 0, 0, 0,
	ORBIS_PAD_BUTTON_TOUCH_PAD,
};

inline float ps4_stick_axis(uint8_t p_value) {
	const int centered = static_cast<int>(p_value) - 128;
	return centered / (centered < 0 ? 128.0f : 127.0f);
}

inline float ps4_trigger_axis(uint8_t p_value) {
	// Input's full-axis controller mapping converts this back to [0,1].
	return (p_value / 255.0f) * 2.0f - 1.0f;
}

#endif
