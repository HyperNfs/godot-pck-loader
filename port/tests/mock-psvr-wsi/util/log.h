#pragma once
static inline void mesa_logi(const char *fmt, ...) { (void)fmt; }
#define mesa_loge mesa_logi
#define mesa_logw mesa_logi
