#include "sysfs.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "procfs.h"

int sysfs_read_attr(const char *path, char *out, size_t out_size) {
    char *raw = procfs_read_file(path);
    if (!raw) return 0;
    lhi_trim(out, out_size, raw);
    free(raw);
    return 1;
}

void sysfs_join(char *out, size_t out_size, const char *dir, const char *attr) {
    snprintf(out, out_size, "%s/%s", dir, attr);
}

int sysfs_read_ll(const char *dir, const char *attr, long long *out) {
    char path[512], val[64];
    sysfs_join(path, sizeof(path), dir, attr);
    if (!sysfs_read_attr(path, val, sizeof(val))) return 0;
    char *end = NULL;
    long long v = strtoll(val, &end, 10);
    if (end == val) return 0;
    *out = v;
    return 1;
}

int sysfs_link_basename(const char *path, char *out, size_t out_size) {
    char target[512];
    ssize_t n = readlink(path, target, sizeof(target) - 1);
    if (n <= 0) return 0;
    target[n] = '\0';
    const char *base = strrchr(target, '/');
    lhi_trim(out, out_size, base ? base + 1 : target);
    return 1;
}

int sysfs_list(const char *path, char names[][64], int max) {
    DIR *d = opendir(path);
    if (!d) return 0;
    int count = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && count < max) {
        if (e->d_name[0] == '.') continue;
        snprintf(names[count], 64, "%s", e->d_name);
        count++;
    }
    closedir(d);
    return count;
}
