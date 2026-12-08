#include "collector.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../collectors/collectors.h"

void lhi_collect_all(lhi_report *r) {
    memset(r, 0, sizeof(*r));
    collect_system(r);
    collect_cpu(r);
    collect_memory(r);
    collect_pci(r);
    collect_usb(r);
    collect_gpu(r); /* after PCI: names come from the PCI database */
    collect_storage(r);
    collect_network(r);
    collect_thermal(r);
}

static int cmp_str(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

int lhi_inventory_keys(const lhi_report *r, char keys[][160], int max) {
    int n = 0;
    for (int i = 0; i < r->pci_count && n < max; i++)
        snprintf(keys[n++], 160, "pci %s %04x:%04x %s",
                 r->pci[i].address, r->pci[i].vendor_id, r->pci[i].device_id, r->pci[i].device_name);
    for (int i = 0; i < r->usb_count && n < max; i++)
        snprintf(keys[n++], 160, "usb %s %04x:%04x %s",
                 r->usb[i].bus_id, r->usb[i].vendor_id, r->usb[i].product_id, r->usb[i].product);
    for (int i = 0; i < r->disk_count && n < max; i++)
        snprintf(keys[n++], 160, "disk %s %s %llu",
                 r->disks[i].name, r->disks[i].model, r->disks[i].size_bytes);
    for (int i = 0; i < r->gpu_count && n < max; i++)
        snprintf(keys[n++], 160, "gpu %s %04x:%04x %s",
                 r->gpus[i].drm_card, r->gpus[i].vendor_id, r->gpus[i].device_id, r->gpus[i].name);
    qsort(keys, (size_t)n, 160, cmp_str);
    return n;
}

static int contains(char keys[][160], int n, const char *key) {
    for (int i = 0; i < n; i++) if (strcmp(keys[i], key) == 0) return 1;
    return 0;
}

int lhi_diff_keys(char baseline[][160], int n_base, char current[][160], int n_cur,
                  char *out, unsigned long out_size) {
    unsigned long used = 0;
    int changes = 0;
    out[0] = '\0';
    for (int i = 0; i < n_cur; i++) {
        if (!contains(baseline, n_base, current[i])) {
            used += (unsigned long)snprintf(out + used, out_size - used, "ADDED:   %s\n", current[i]);
            changes++;
        }
    }
    for (int i = 0; i < n_base; i++) {
        if (!contains(current, n_cur, baseline[i])) {
            used += (unsigned long)snprintf(out + used, out_size - used, "REMOVED: %s\n", baseline[i]);
            changes++;
        }
    }
    return changes;
}
