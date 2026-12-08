#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>

#include "../platform/procfs.h"
#include "collectors.h"

void collect_system(lhi_report *r) {
    struct utsname u;
    if (uname(&u) == 0) {
        snprintf(r->system.kernel_release, sizeof(r->system.kernel_release), "%s", u.release);
        snprintf(r->system.kernel_version, sizeof(r->system.kernel_version), "%s", u.version);
        snprintf(r->system.arch, sizeof(r->system.arch), "%s", u.machine);
    }
    gethostname(r->system.hostname, sizeof(r->system.hostname) - 1);
    char *osr = procfs_read_file("/etc/os-release");
    if (osr) {
        /* PRETTY_NAME is KEY=value form; parse directly. */
        const char *p = strstr(osr, "PRETTY_NAME=");
        if (p) {
            p += strlen("PRETTY_NAME=");
            char tmp[256];
            lhi_trim(tmp, sizeof(tmp), p);
            size_t len = strcspn(tmp, "\n");
            tmp[len] = '\0';
            if (tmp[0] == '"' && len >= 2) {
                memmove(tmp, tmp + 1, len - 2);
                tmp[len - 2] = '\0';
            }
            snprintf(r->system.distro, sizeof(r->system.distro), "%s", tmp);
        }
        free(osr);
    }
    char *up = procfs_read_file("/proc/uptime");
    if (up) {
        r->system.uptime_seconds = strtod(up, NULL);
        free(up);
    }
}
