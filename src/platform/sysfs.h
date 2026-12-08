#ifndef LHI_SYSFS_H
#define LHI_SYSFS_H

#include <stddef.h>

/* Read a sysfs attribute file, trimmed, into out. Returns 1 on success. */
int sysfs_read_attr(const char *path, char *out, size_t out_size);

/* Read a sysfs attribute as a long long. Returns 1 on success. */
int sysfs_read_ll(const char *dir, const char *attr, long long *out);

/* Build "<dir>/<attr>" into out. */
void sysfs_join(char *out, size_t out_size, const char *dir, const char *attr);

/* Basename of the target of a symlink (e.g. driver links). Returns 1 on success. */
int sysfs_link_basename(const char *path, char *out, size_t out_size);

/* List entry names of a directory (skipping . and ..).
 * Returns the number of entries stored (up to max). */
int sysfs_list(const char *path, char names[][64], int max);

#endif
