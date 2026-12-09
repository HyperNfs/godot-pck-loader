// SPDX-License-Identifier: MIT
// Compile with the patched Godot volk.c and -DPS4_ENABLED; no GPU is required.
#include "volk.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static unsigned queries;
static bool version_available = true;

static VkResult VKAPI_CALL test_version(uint32_t *version) {
	assert(version);
	*version = VK_API_VERSION_1_3;
	return VK_SUCCESS;
}

static VkResult VKAPI_CALL test_create(const VkInstanceCreateInfo *info,
		const VkAllocationCallbacks *allocator, VkInstance *instance) {
	(void)info;
	(void)allocator;
	assert(instance);
	*instance = (VkInstance)(uintptr_t)1;
	return VK_SUCCESS;
}

PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr(VkInstance instance, const char *name) {
	assert(instance == VK_NULL_HANDLE && name);
	queries++;
	if (strcmp(name, "vkEnumerateInstanceVersion") == 0 && version_available) {
		return (PFN_vkVoidFunction)test_version;
	}
	if (strcmp(name, "vkCreateInstance") == 0) {
		return (PFN_vkVoidFunction)test_create;
	}
	return NULL;
}

int main(void) {
	assert(volkInitialize() == VK_SUCCESS);
	assert(queries > 0);
	assert(vkGetInstanceProcAddr == vk_icdGetInstanceProcAddr);
	assert(vkCreateInstance == test_create);
	assert(vkEnumerateInstanceVersion == test_version);
	assert(volkGetInstanceVersion() == VK_API_VERSION_1_3);
	assert(volkGetLoadedInstance() == VK_NULL_HANDLE);
	volkFinalize();
	assert(vkGetInstanceProcAddr == NULL && vkCreateInstance == NULL);
	assert(volkGetInstanceVersion() == 0);

	version_available = false;
	assert(volkInitialize() == VK_SUCCESS);
	assert(vkEnumerateInstanceVersion == NULL);
	assert(volkGetInstanceVersion() == VK_API_VERSION_1_0);
	volkFinalize();
	puts("PS4 static Volk loader tests passed: ICD dispatch, version fallback, shutdown and reinitialization");
	return 0;
}
