#include <stdio.h>
#include <string.h>

#include "../platform/sysfs.h"
#include "collectors.h"

void collect_thermal(lhi_report *r) {
    char zones[64][64];
    int n = sysfs_list("/sys/class/thermal", zones, 64);
    for (int i = 0; i < n && r->thermal_count < LHI_MAX_THERMALS; i++) {
        if (strncmp(zones[i], "thermal_zone", 12) != 0) continue;
        char dir[512];
        snprintf(dir, sizeof(dir), "/sys/class/thermal/%s", zones[i]);
        long long milli = 0;
        if (!sysfs_read_ll(dir, "temp", &milli)) continue;
        lhi_thermal *t = &r->thermals[r->thermal_count];
        memset(t, 0, sizeof(*t));
        char type[96] = "";
        char path[560];
        sysfs_join(path, sizeof(path), dir, "type");
        sysfs_read_attr(path, type, sizeof(type));
        snprintf(t->name, sizeof(t->name), "%s (%s)", zones[i], type);
        t->temp_celsius = milli / 1000.0;
        r->thermal_count++;
    }
}
