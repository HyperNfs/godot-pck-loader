// SPDX-License-Identifier: MIT
#ifndef JOYPAD_PS4_H
#define JOYPAD_PS4_H

#include <stdint.h>

// shortcut: one controller for the initial user, expand when multiplayer is needed.
class JoypadPS4 {
	int handle = -1;
	int last_open_error = 0;
	uint64_t next_open_usec = 0;
	bool initialized = false;
	bool connected = false;

	void disconnect();

public:
	void initialize();
	void process();
	void finish();
};

#endif
