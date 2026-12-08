#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/platform/procfs.h"

int main(void) {
    const char *cpuinfo =
        "processor\t: 0\n"
        "model name\t: Test CPU X2000\n"
        "vendor_id\t: GenuineTest\n"
        "cpu cores\t: 8\n"
        "cpu MHz\t\t: 3400.000\n";
    char out[256];
    assert(procfs_lookup(cpuinfo, "model name", out, sizeof(out)) == 1);
    assert(strcmp(out, "Test CPU X2000") == 0);
    assert(procfs_lookup(cpuinfo, "vendor_id", out, sizeof(out)) == 1);
    assert(strcmp(out, "GenuineTest") == 0);
    assert(procfs_lookup(cpuinfo, "cpu cores", out, sizeof(out)) == 1);
    assert(strcmp(out, "8") == 0);
    assert(procfs_lookup(cpuinfo, "missing key", out, sizeof(out)) == 0);

    const char *meminfo = "MemTotal:       16384000 kB\nMemAvailable:  8192000 kB\n";
    assert(procfs_lookup(meminfo, "MemTotal", out, sizeof(out)) == 1);
    assert(strncmp(out, "16384000", 8) == 0);

    char trimmed[64];
    lhi_trim(trimmed, sizeof(trimmed), "  hello world \n");
    assert(strcmp(trimmed, "hello world") == 0);

    printf("test_procfs: OK\n");
    return 0;
}
