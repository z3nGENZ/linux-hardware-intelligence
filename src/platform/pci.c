#include "pci.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "procfs.h"
#include "sysfs.h"

#ifdef HAVE_LIBPCI
#include <pci/pci.h>

int pci_enumerate(lhi_pci_device *out, int max) {
    struct pci_access *acc = pci_alloc();
    if (!acc) return 0;
    pci_init(acc);
    pci_scan_bus(acc);
    int count = 0;
    for (struct pci_dev *dev = acc->devices; dev && count < max; dev = dev->next) {
        lhi_pci_device *d = &out[count];
        memset(d, 0, sizeof(*d));
        snprintf(d->address, sizeof(d->address), "%04x:%02x:%02x.%d",
                 dev->domain, dev->bus, dev->dev, dev->func);
        d->vendor_id = pci_read_word(dev, PCI_VENDOR_ID);
        d->device_id = pci_read_word(dev, PCI_DEVICE_ID);
        d->class_id = pci_read_word(dev, PCI_CLASS_DEVICE);
        char namebuf[512];
        pci_lookup_name(acc, namebuf, sizeof(namebuf), PCI_LOOKUP_VENDOR, d->vendor_id);
        snprintf(d->vendor_name, sizeof(d->vendor_name), "%s", namebuf);
        pci_lookup_name(acc, namebuf, sizeof(namebuf), PCI_LOOKUP_DEVICE, d->vendor_id, d->device_id);
        snprintf(d->device_name, sizeof(d->device_name), "%s", namebuf);
        count++;
    }
    pci_cleanup(acc);
    return count;
}

#else /* sysfs fallback */

static unsigned int hex_attr(const char *dir, const char *attr) {
    char path[512], val[64];
    sysfs_join(path, sizeof(path), dir, attr);
    if (!sysfs_read_attr(path, val, sizeof(val))) return 0;
    return (unsigned int)strtoul(val, NULL, 0);
}

int pci_enumerate(lhi_pci_device *out, int max) {
    char names[LHI_MAX_PCI][64];
    int n = sysfs_list("/sys/bus/pci/devices", names, LHI_MAX_PCI);
    int count = 0;
    for (int i = 0; i < n && count < max; i++) {
        char dir[512];
        snprintf(dir, sizeof(dir), "/sys/bus/pci/devices/%s", names[i]);
        lhi_pci_device *d = &out[count];
        memset(d, 0, sizeof(*d));
        snprintf(d->address, sizeof(d->address), "%s", names[i]);
        d->vendor_id = hex_attr(dir, "vendor");
        d->device_id = hex_attr(dir, "device");
        d->class_id = hex_attr(dir, "class") >> 8;
        snprintf(d->vendor_name, sizeof(d->vendor_name), "vendor 0x%04x", d->vendor_id);
        snprintf(d->device_name, sizeof(d->device_name), "device 0x%04x", d->device_id);
        count++;
    }
    return count;
}
#endif

int usb_enumerate(lhi_usb_device *out, int max) {
    char names[LHI_MAX_USB * 2][64];
    int n = sysfs_list("/sys/bus/usb/devices", names, LHI_MAX_USB * 2);
    int count = 0;
    for (int i = 0; i < n && count < max; i++) {
        /* Interface entries look like "1-2:1.0"; real devices have idVendor. */
        if (strchr(names[i], ':')) continue;
        char dir[512], path[560], val[64];
        snprintf(dir, sizeof(dir), "/sys/bus/usb/devices/%s", names[i]);
        sysfs_join(path, sizeof(path), dir, "idVendor");
        if (!sysfs_read_attr(path, val, sizeof(val))) continue;
        lhi_usb_device *d = &out[count];
        memset(d, 0, sizeof(*d));
        snprintf(d->bus_id, sizeof(d->bus_id), "%s", names[i]);
        d->vendor_id = (unsigned int)strtoul(val, NULL, 16);
        sysfs_join(path, sizeof(path), dir, "idProduct");
        if (sysfs_read_attr(path, val, sizeof(val)))
            d->product_id = (unsigned int)strtoul(val, NULL, 16);
        sysfs_join(path, sizeof(path), dir, "product");
        sysfs_read_attr(path, d->product, sizeof(d->product));
        sysfs_join(path, sizeof(path), dir, "manufacturer");
        sysfs_read_attr(path, d->manufacturer, sizeof(d->manufacturer));
        count++;
    }
    return count;
}
