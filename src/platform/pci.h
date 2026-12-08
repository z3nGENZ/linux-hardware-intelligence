#ifndef LHI_PCI_H
#define LHI_PCI_H

#include "../model.h"

/* Enumerate PCI devices. Uses libpci when built with HAVE_LIBPCI
 * (vendor/device names from the PCI database); otherwise falls back
 * to a pure sysfs scan of /sys/bus/pci/devices. */
int pci_enumerate(lhi_pci_device *out, int max);

/* Enumerate USB devices from /sys/bus/usb/devices. */
int usb_enumerate(lhi_usb_device *out, int max);

#endif
