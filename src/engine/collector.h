#ifndef LHI_COLLECTOR_H
#define LHI_COLLECTOR_H

#include "../model.h"

/* Run every collector and fill the unified model. */
void lhi_collect_all(lhi_report *r);

/* Serialize the full report as JSON. Caller frees. */
char *lhi_report_to_json(const lhi_report *r);

/* Hardware change detection: build the sorted inventory key list
 * (PCI/USB/disk/GPU identities) used for baseline comparison. */
int lhi_inventory_keys(const lhi_report *r, char keys[][160], int max);

/* Compare two key sets; writes human-readable added/removed lines. */
int lhi_diff_keys(char baseline[][160], int n_base, char current[][160], int n_cur,
                  char *out, unsigned long out_size);

#endif
