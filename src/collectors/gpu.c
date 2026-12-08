#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../platform/sysfs.h"
#include "collectors.h"

/* GPU detection: walk DRM cards in sysfs. Vendor from the PCI vendor id,
 * driver from the device/driver symlink, name from the PCI inventory
 * (matched on vendor+device) when the engine collected it first. */
static const char *vendor_name(unsigned int id, char *buf, size_t size) {
    const char *name = "other";
    if (id == 0x8086) name = "intel";
    else if (id == 0x10de) name = "nvidia";
    else if (id == 0x1002) name = "amd";
    snprintf(buf, size, "%s", name);
    return buf;
}

void collect_gpu(lhi_report *r) {
    char cards[32][64];
    int n = sysfs_list("/sys/class/drm", cards, 32);
    for (int i = 0; i < n && r->gpu_count < LHI_MAX_GPUS; i++) {
        /* Only real cards: cardN (skip cardN-Connector entries). */
        if (strncmp(cards[i], "card", 4) != 0 || strchr(cards[i], '-')) continue;
        char dir[512], path[560], val[64];
        snprintf(dir, sizeof(dir), "/sys/class/drm/%s/device", cards[i]);
        sysfs_join(path, sizeof(path), dir, "vendor");
        if (!sysfs_read_attr(path, val, sizeof(val))) continue;
        unsigned int vid = (unsigned int)strtoul(val, NULL, 0);
        sysfs_join(path, sizeof(path), dir, "device");
        unsigned int did = 0;
        if (sysfs_read_attr(path, val, sizeof(val))) did = (unsigned int)strtoul(val, NULL, 0);

        lhi_gpu *g = &r->gpus[r->gpu_count];
        memset(g, 0, sizeof(*g));
        char vbuf[64];
        snprintf(g->vendor, sizeof(g->vendor), "%s", vendor_name(vid, vbuf, sizeof(vbuf)));
        g->vendor_id = vid;
        g->device_id = did;
        snprintf(g->drm_card, sizeof(g->drm_card), "%s", cards[i]);
        sysfs_join(path, sizeof(path), dir, "driver");
        sysfs_link_basename(path, g->driver, sizeof(g->driver));
        /* Name from PCI inventory when available. */
        snprintf(g->name, sizeof(g->name), "GPU 0x%04x:0x%04x", vid, did);
        for (int j = 0; j < r->pci_count; j++) {
            if (r->pci[j].vendor_id == vid && r->pci[j].device_id == did &&
                r->pci[j].device_name[0] && strncmp(r->pci[j].device_name, "device 0x", 9) != 0) {
                snprintf(g->name, sizeof(g->name), "%s", r->pci[j].device_name);
                break;
            }
        }
        r->gpu_count++;
    }
}
