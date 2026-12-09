// SPDX-License-Identifier: MIT
// OpenOrbis libc++ requires this ABI hook; do not drop thread-local destructors.
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>

namespace {
struct Destructor {
	void (*function)(void *);
	void *object;
	Destructor *next;
};
struct State {
	Destructor *head;
};
pthread_key_t key;
pthread_once_t once = PTHREAD_ONCE_INIT;
int key_error = EAGAIN;

void destroy_state(void *p_state) {
	State *state = static_cast<State *>(p_state);
	// pthread clears the key before calling us; retain it for reentrant registration.
	if (pthread_setspecific(key, state) != 0) {
		abort();
	}
	while (state->head) {
		Destructor *entry = state->head;
		state->head = entry->next;
		void (*function)(void *) = entry->function;
		void *object = entry->object;
		free(entry);
		function(object);
	}
	if (pthread_setspecific(key, nullptr) != 0) {
		abort();
	}
	free(state);
}

void destroy_main_thread_state() {
	void *state = pthread_getspecific(key);
	if (state) {
		destroy_state(state);
	}
}

void create_key() {
	key_error = pthread_key_create(&key, destroy_state);
	if (key_error == 0 && atexit(destroy_main_thread_state) != 0) {
		pthread_key_delete(key);
		key_error = ENOMEM;
	}
}
} // namespace

// shortcut: static engine only; implement DSO lifetime pinning before unloadable GDExtensions.
extern "C" int __cxa_thread_atexit_impl(void (*p_destructor)(void *), void *p_object, void *) {
	if (!p_destructor || pthread_once(&once, create_key) != 0 || key_error != 0) {
		return -1;
	}
	State *state = static_cast<State *>(pthread_getspecific(key));
	if (!state) {
		state = static_cast<State *>(calloc(1, sizeof(State)));
		if (!state) {
			return -1;
		}
		if (pthread_setspecific(key, state) != 0) {
			free(state);
			return -1;
		}
	}
	Destructor *entry = static_cast<Destructor *>(malloc(sizeof(Destructor)));
	if (!entry) {
		return -1;
	}
	*entry = { p_destructor, p_object, state->head };
	state->head = entry;
	return 0;
}
