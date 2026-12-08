#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../platform/procfs.h"
#include "collectors.h"

void collect_cpu(lhi_report *r) {
    char *info = procfs_read_file("/proc/cpuinfo");
    if (!info) return;
    char val[512];
    if (procfs_lookup(info, "model name", val, sizeof(val)))
        snprintf(r->cpu.model_name, sizeof(r->cpu.model_name), "%s", val);
    else if (procfs_lookup(info, "Model", val, sizeof(val))) /* ARM */
        snprintf(r->cpu.model_name, sizeof(r->cpu.model_name), "%s", val);
    if (procfs_lookup(info, "vendor_id", val, sizeof(val)))
        snprintf(r->cpu.vendor, sizeof(r->cpu.vendor), "%s", val);
    if (procfs_lookup(info, "cpu cores", val, sizeof(val)))
        r->cpu.physical_cores = atoi(val);
    if (procfs_lookup(info, "cpu MHz", val, sizeof(val)))
        r->cpu.current_mhz = strtod(val, NULL);
    int procs = 0;
    const char *p = info;
    while ((p = strstr(p, "processor")) != NULL) { procs++; p += 9; }
    r->cpu.logical_processors = procs;
    if (r->cpu.physical_cores == 0) r->cpu.physical_cores = procs;
    free(info);

    /* Max frequency from cpufreq sysfs, when exposed. */
    char freq[64];
    extern int sysfs_read_attr(const char *, char *, size_t);
    if (sysfs_read_attr("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", freq, sizeof(freq)))
        r->cpu.max_mhz = strtod(freq, NULL) / 1000.0;
}
