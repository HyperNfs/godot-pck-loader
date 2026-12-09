// SPDX-License-Identifier: MIT
#include "joypad_ps4.h"
#include "pad_state_ps4.h"
#include "core/input/input.h"
#include "core/os/os.h"
#include <orbis/Pad.h>
#include <orbis/UserService.h>

static constexpr int DEVICE_ID = 0;
static constexpr const char *PAD_GUID = "5053344e41544956454453340000000000";
static_assert(sizeof(OrbisPadData) == 120, "Unexpected native Pad ABI");
static_assert(sizeof(PS4_PAD_BUTTON_MASKS) / sizeof(uint32_t) == static_cast<size_t>(JoyButton::SDL_MAX), "Button map size mismatch");

void JoypadPS4::initialize() {
	int rc = sceUserServiceInitialize(nullptr);
	ERR_FAIL_COND_MSG(rc != 0 && rc != static_cast<int>(ORBIS_USER_SERVICE_ERROR_ALREADY_INITIALIZED),
			vformat("PS4 Pad UserService initialization failed: %d", rc));
	rc = scePadInit();
	ERR_FAIL_COND_MSG(rc != 0, vformat("PS4 Pad initialization failed: %d", rc));
	Input::get_singleton()->add_joy_mapping(String(PAD_GUID) + ",Native DualShock 4,"
			"a:b0,b:b1,x:b2,y:b3,back:b4,guide:b5,start:b6,leftstick:b7,rightstick:b8,"
			"leftshoulder:b9,rightshoulder:b10,dpup:b11,dpdown:b12,dpleft:b13,dpright:b14,"
			"touchpad:b20,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:a4,righttrigger:a5,");
	initialized = true;
	print_line("PS4 native DS4 input initialized; waiting for initial user's controller.");
}

void JoypadPS4::disconnect() {
	if (connected && Input::get_singleton()) {
		Input::get_singleton()->joy_connection_changed(DEVICE_ID, false, "");
		print_line("PS4 DS4 disconnected; input states released.");
	}
	connected = false;
}

void JoypadPS4::process() {
	if (!initialized) {
		return;
	}
	if (handle < 0) {
		const uint64_t now = OS::get_singleton()->get_ticks_usec();
		if (now < next_open_usec) {
			return;
		}
		next_open_usec = now + 1000000;
		int user = -1;
		int rc = sceUserServiceGetInitialUser(&user);
		if (rc == 0) {
			rc = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
		}
		if (rc < 0) {
			if (rc != last_open_error) {
				WARN_PRINT(vformat("PS4 DS4 user/open failed: %d", rc));
				last_open_error = rc;
			}
			return;
		}
		handle = rc;
		last_open_error = 0;
	}
	OrbisPadData data = {};
	const int rc = scePadReadState(handle, &data);
	if (rc < 0) {
		disconnect();
		scePadClose(handle);
		handle = -1;
		WARN_PRINT(vformat("PS4 DS4 read failed: %d; retrying", rc));
		return;
	}
	if (!data.connected) {
		disconnect();
		return;
	}
	Input *input = Input::get_singleton();
	if (!connected) {
		input->joy_connection_changed(DEVICE_ID, true, "Native DualShock 4", PAD_GUID);
		connected = true;
		print_line("PS4 DS4 connected as Godot joypad 0.");
	}
	for (size_t i = 0; i < static_cast<size_t>(JoyButton::SDL_MAX); i++) {
		if (PS4_PAD_BUTTON_MASKS[i]) {
			input->joy_button(DEVICE_ID, static_cast<JoyButton>(i), (data.buttons & PS4_PAD_BUTTON_MASKS[i]) != 0);
		}
	}
	input->joy_axis(DEVICE_ID, JoyAxis::LEFT_X, ps4_stick_axis(data.leftStick.x));
	input->joy_axis(DEVICE_ID, JoyAxis::LEFT_Y, ps4_stick_axis(data.leftStick.y));
	input->joy_axis(DEVICE_ID, JoyAxis::RIGHT_X, ps4_stick_axis(data.rightStick.x));
	input->joy_axis(DEVICE_ID, JoyAxis::RIGHT_Y, ps4_stick_axis(data.rightStick.y));
	input->joy_axis(DEVICE_ID, JoyAxis::TRIGGER_LEFT, ps4_trigger_axis(data.analogButtons.l2));
	input->joy_axis(DEVICE_ID, JoyAxis::TRIGGER_RIGHT, ps4_trigger_axis(data.analogButtons.r2));
}

void JoypadPS4::finish() {
	disconnect();
	if (handle >= 0) {
		scePadClose(handle);
		handle = -1;
	}
	initialized = false;
}
