#include "../platform/pci.h"
#include "collectors.h"

void collect_pci(lhi_report *r) {
    r->pci_count = pci_enumerate(r->pci, LHI_MAX_PCI);
}

void collect_usb(lhi_report *r) {
    r->usb_count = usb_enumerate(r->usb, LHI_MAX_USB);
}
