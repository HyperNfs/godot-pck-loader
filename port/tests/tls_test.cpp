// SPDX-License-Identifier: MIT
// Host pthread contract test for the ABI hook, not a PS4 runtime test.
#include <assert.h>
#include <pthread.h>
#include <stdlib.h>

extern "C" int __cxa_thread_atexit_impl(void (*)(void *), void *, void *);

struct Record;
struct Entry {
	Record *record;
	int value;
};
struct Record {
	int values[4] = {};
	int count = 0;
	Entry entries[3];
};

static void callback(void *p_entry) {
	Entry *entry = static_cast<Entry *>(p_entry);
	Record *record = entry->record;
	assert(record->count < 4);
	record->values[record->count++] = entry->value;
	if (entry->value == 2) {
		assert(__cxa_thread_atexit_impl(callback, &record->entries[2], nullptr) == 0);
	}
}

static void prepare(Record &record) {
	for (int i = 0; i < 3; i++) {
		record.entries[i] = { &record, i + 1 };
	}
}

static void check(const Record &record) {
	assert(record.count == 3);
	assert(record.values[0] == 2 && record.values[1] == 3 && record.values[2] == 1);
}

static void *worker(void *p_record) {
	Record *record = static_cast<Record *>(p_record);
	assert(__cxa_thread_atexit_impl(callback, &record->entries[0], nullptr) == 0);
	assert(__cxa_thread_atexit_impl(callback, &record->entries[1], nullptr) == 0);
	return nullptr;
}

static Record main_record;
static void check_main_shutdown() {
	check(main_record);
}

int main() {
	assert(__cxa_thread_atexit_impl(nullptr, nullptr, nullptr) == -1);
	// Registered before the hook's atexit handler, so it checks the completed cleanup.
	assert(atexit(check_main_shutdown) == 0);
	Record records[4];
	pthread_t threads[4];
	for (int i = 0; i < 4; i++) {
		prepare(records[i]);
		assert(pthread_create(&threads[i], nullptr, worker, &records[i]) == 0);
	}
	for (int i = 0; i < 4; i++) {
		assert(pthread_join(threads[i], nullptr) == 0);
		check(records[i]);
	}
	prepare(main_record);
	worker(&main_record);
	assert(main_record.count == 0);
}
