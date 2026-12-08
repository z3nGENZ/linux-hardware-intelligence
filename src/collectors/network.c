#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "../platform/sysfs.h"
#include "collectors.h"

void collect_network(lhi_report *r) {
    char names[64][64];
    int n = sysfs_list("/sys/class/net", names, 64);
    for (int i = 0; i < n && r->netif_count < LHI_MAX_NETIFS; i++) {
        char dir[512], path[560];
        snprintf(dir, sizeof(dir), "/sys/class/net/%s", names[i]);
        lhi_netif *iface = &r->netifs[r->netif_count];
        memset(iface, 0, sizeof(*iface));
        snprintf(iface->name, sizeof(iface->name), "%s", names[i]);
        sysfs_join(path, sizeof(path), dir, "address");
        sysfs_read_attr(path, iface->mac, sizeof(iface->mac));
        sysfs_join(path, sizeof(path), dir, "operstate");
        if (!sysfs_read_attr(path, iface->state, sizeof(iface->state)))
            snprintf(iface->state, sizeof(iface->state), "unknown");
        long long speed = -1;
        sysfs_read_ll(dir, "speed", &speed);
        iface->speed_mbps = speed;
        sysfs_join(path, sizeof(path), dir, "device/driver");
        sysfs_link_basename(path, iface->driver, sizeof(iface->driver));
        sysfs_join(path, sizeof(path), dir, "wireless");
        struct stat st;
        iface->is_wireless = (stat(path, &st) == 0);
        r->netif_count++;
    }
}
