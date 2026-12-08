#ifndef LHI_COLLECTORS_H
#define LHI_COLLECTORS_H

#include "../model.h"

void collect_system(lhi_report *r);
void collect_cpu(lhi_report *r);
void collect_memory(lhi_report *r);
void collect_gpu(lhi_report *r);
void collect_storage(lhi_report *r);
void collect_network(lhi_report *r);
void collect_thermal(lhi_report *r);
void collect_pci(lhi_report *r);
void collect_usb(lhi_report *r);

#endif
