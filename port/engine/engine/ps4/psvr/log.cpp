#include "log.h"
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <orbis/libkernel.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static FILE *file;
static unsigned bytes;
void log_init()
{
    pthread_mutex_lock(&lock);
    if (!file) {
        mkdir("/data/opensaber", 0755);
        mkdir("/data/opensaber/godot", 0755);
        bytes = 0;
        file = fopen("/data/opensaber/godot/psvr-native.log", "w");
        if (file) setvbuf(file, nullptr, _IOLBF, 0);
        else printf("Cannot open /data/opensaber/godot/psvr-native.log; logging to stdout only\n");
    }
    pthread_mutex_unlock(&lock);
}
void log_printf(const char *fmt, ...)
{
    char body[512];
    va_list ap;
    va_start(ap, fmt); vsnprintf(body, sizeof(body), fmt, ap); va_end(ap);
    pthread_mutex_lock(&lock);
    const unsigned long long ms = sceKernelGetProcessTime()/1000;
    printf("[%llu.%03llu] %s\n", ms/1000, ms%1000, body);
    if (file && bytes < 4*1024*1024) {
        const int written = fprintf(file, "[%llu.%03llu] %s\n", ms/1000, ms%1000, body);
        if (written < 0) { fclose(file); file = nullptr; }
        else bytes += written;
    }
    pthread_mutex_unlock(&lock);
}
