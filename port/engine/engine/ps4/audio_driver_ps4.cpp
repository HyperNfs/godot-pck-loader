// SPDX-License-Identifier: MIT
#include "audio_driver_ps4.h"

#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <string.h>

Error AudioDriverPS4::init() {
	ERR_FAIL_COND_V(port >= 0 || thread.is_started(), ERR_ALREADY_IN_USE);
	int rc = sceUserServiceInitialize(nullptr);
	ERR_FAIL_COND_V_MSG(rc != 0 && rc != static_cast<int>(ORBIS_USER_SERVICE_ERROR_ALREADY_INITIALIZED), ERR_CANT_OPEN,
			vformat("PS4 UserService initialization failed: %d", rc));
	rc = sceAudioOutInit();
	ERR_FAIL_COND_V_MSG(rc != 0 && rc != static_cast<int>(ORBIS_AUDIO_OUT_ERROR_ALREADY_INIT), ERR_CANT_OPEN,
			vformat("PS4 AudioOut initialization failed: %d", rc));
	const int opened_port = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
			FRAMES, MIX_RATE, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	ERR_FAIL_COND_V_MSG(opened_port <= 0, ERR_CANT_OPEN, vformat("PS4 AudioOut port open failed: %d", opened_port));
	port = opened_port;
	active.clear();
	exit_thread.clear();
	if (thread.start(thread_func, this) == Thread::UNASSIGNED_ID) {
		sceAudioOutClose(port);
		port = -1;
		return ERR_CANT_CREATE;
	}
	return OK;
}

void AudioDriverPS4::thread_func(void *p_userdata) {
	AudioDriverPS4 *driver = static_cast<AudioDriverPS4 *>(p_userdata);
	while (!driver->exit_thread.is_set()) {
		// Wait before reusing the one buffer submitted to the device.
		int rc = sceAudioOutOutput(driver->port, nullptr);
		if (rc < 0) {
			ERR_PRINT(vformat("PS4 AudioOut wait failed: %d", rc));
			break;
		}
		if (driver->exit_thread.is_set()) {
			break;
		}
		driver->lock();
		driver->start_counting_ticks();
		if (driver->active.is_set()) {
			driver->audio_server_process(FRAMES, driver->mix_buffer);
			for (int i = 0; i < FRAMES * 2; i++) {
				driver->output_buffer[i] = driver->mix_buffer[i] >> 16;
			}
		} else {
			memset(driver->output_buffer, 0, sizeof(driver->output_buffer));
		}
		driver->stop_counting_ticks();
		driver->unlock();
		rc = sceAudioOutOutput(driver->port, driver->output_buffer);
		if (rc < 0) {
			ERR_PRINT(vformat("PS4 AudioOut submit failed: %d", rc));
			break;
		}
	}
	driver->active.clear();
	driver->exit_thread.set();
}

void AudioDriverPS4::finish() {
	exit_thread.set();
	if (thread.is_started()) {
		thread.wait_to_finish();
	}
	if (port >= 0) {
		sceAudioOutClose(port);
		port = -1;
	}
}
