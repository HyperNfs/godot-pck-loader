#pragma once
// Local-only log, overwritten on launch; capped at 4 MiB. Also written to stdout.
void log_init();
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...) log_printf(__VA_ARGS__)
