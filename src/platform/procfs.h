#ifndef LHI_PROCFS_H
#define LHI_PROCFS_H

#include <stddef.h>

/* Read an entire file into a freshly malloc'd, NUL-terminated buffer.
 * Returns NULL on failure. Caller frees. */
char *procfs_read_file(const char *path);

/* Read one line's value for "key: value" style files (cpuinfo/meminfo).
 * Looks up `key` at line start followed by optional spaces and ':'.
 * Writes the trimmed value into out. Returns 1 when found. */
int procfs_lookup(const char *text, const char *key, char *out, size_t out_size);

/* Copy a trimmed string: strips leading/trailing whitespace and newline. */
void lhi_trim(char *dst, size_t dst_size, const char *src);

#endif
