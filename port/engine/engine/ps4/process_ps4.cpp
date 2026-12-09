// SPDX-License-Identifier: MIT
#include <orbis/libkernel.h>
#ifdef VULKAN_ENABLED
#include <orbis/GnmDriver.h>
#endif

// Both libkernel _exit and native libc _Exit trigger SIGSYS on the test console.
// shortcut: wait for shell termination; implement PS4-managed exit before enabling auto-quit.
extern "C" [[noreturn]] void _exit(int status) {
	sceKernelDebugOutText(0, "Godot: process exit %d deferred; PS4-managed shutdown is not implemented.\n", status);
#ifdef VULKAN_ENABLED
	bool checkpoint_error_logged = false;
#endif
	while (true) {
#ifdef VULKAN_ENABLED
		// GPU apps must keep reaching the suspend checkpoint even after rendering stops.
		const int32_t result = sceGnmSubmitDone();
		if (result != 0 && !checkpoint_error_logged) {
			sceKernelDebugOutText(0, "Godot: parked suspend checkpoint failed: 0x%x\n", (unsigned)result);
			checkpoint_error_logged = true;
		}
#endif
		sceKernelUsleep(16667);
	}
}
