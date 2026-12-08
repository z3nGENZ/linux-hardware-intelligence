#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../platform/sysfs.h"
#include "collectors.h"

/* SMART health via smartctl when the tool and permissions allow it.
 * Device names come from /sys/block (kernel-controlled, [a-z0-9] only),
 * so the command line built here cannot be influenced by user input. */
static void smart_status(const char *name, char *out, size_t out_size) {
    snprintf(out, out_size, "unavailable");
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "smartctl -H /dev/%s 2>/dev/null", name);
    FILE *p = popen(cmd, "r");
    if (!p) return;
    char line[512];
    int found = 0;
    while (fgets(line, sizeof(line), p)) {
        if (strstr(line, "SMART overall-health") || strstr(line, "SMART Health Status")) {
            if (strstr(line, "PASSED") || strstr(line, "OK")) snprintf(out, out_size, "PASSED");
            else snprintf(out, out_size, "FAILED");
            found = 1;
            break;
        }
    }
    pclose(p);
    if (!found) snprintf(out, out_size, "unknown");
}

void collect_storage(lhi_report *r) {
    char names[64][64];
    int n = sysfs_list("/sys/block", names, 64);
    for (int i = 0; i < n && r->disk_count < LHI_MAX_DISKS; i++) {
        const char *name = names[i];
        if (strncmp(name, "loop", 4) == 0 || strncmp(name, "ram", 3) == 0) continue;
        char dir[512], path[560];
        snprintf(dir, sizeof(dir), "/sys/block/%s", name);
        long long sectors = 0;
        if (!sysfs_read_ll(dir, "size", &sectors) || sectors == 0) continue;
        lhi_disk *d = &r->disks[r->disk_count];
        memset(d, 0, sizeof(*d));
        snprintf(d->name, sizeof(d->name), "%s", name);
        sysfs_join(path, sizeof(path), dir, "device/model");
        if (!sysfs_read_attr(path, d->model, sizeof(d->model)))
            snprintf(d->model, sizeof(d->model), "unknown");
        long long logical = 512;
        sysfs_read_ll(dir, "queue/logical_block_size", &logical);
        d->size_bytes = (unsigned long long)sectors * (unsigned long long)logical;
        long long rotational = 0;
        sysfs_read_ll(dir, "queue/rotational", &rotational);
        if (strncmp(name, "nvme", 4) == 0) snprintf(d->type, sizeof(d->type), "NVMe");
        else if (rotational) snprintf(d->type, sizeof(d->type), "HDD");
        else snprintf(d->type, sizeof(d->type), "SSD");
        smart_status(name, d->smart_status, sizeof(d->smart_status));
        r->disk_count++;
    }
}
