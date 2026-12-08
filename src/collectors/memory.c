#include <stdlib.h>
#include <string.h>

#include "../platform/procfs.h"
#include "collectors.h"

static unsigned long long kb_value(const char *text, const char *key) {
    char val[128];
    if (!procfs_lookup(text, key, val, sizeof(val))) return 0;
    return strtoull(val, NULL, 10); /* value is in kB for meminfo keys */
}

void collect_memory(lhi_report *r) {
    char *info = procfs_read_file("/proc/meminfo");
    if (!info) return;
    r->memory.total_kb = kb_value(info, "MemTotal");
    r->memory.free_kb = kb_value(info, "MemFree");
    r->memory.available_kb = kb_value(info, "MemAvailable");
    r->memory.buffers_kb = kb_value(info, "Buffers");
    r->memory.cached_kb = kb_value(info, "Cached");
    r->memory.swap_total_kb = kb_value(info, "SwapTotal");
    r->memory.swap_free_kb = kb_value(info, "SwapFree");
    free(info);
}
