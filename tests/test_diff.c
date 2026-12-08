#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/engine/collector.h"

int main(void) {
    char base[4][160] = {"pci a", "usb b", "disk c"};
    char cur[4][160] = {"pci a", "usb b2", "disk c"};
    char out[4096];
    int changes = lhi_diff_keys(base, 3, cur, 3, out, sizeof(out));
    assert(changes == 2);
    assert(strstr(out, "ADDED:   usb b2") != NULL);
    assert(strstr(out, "REMOVED: usb b") != NULL);

    int none = lhi_diff_keys(base, 3, base, 3, out, sizeof(out));
    assert(none == 0);

    printf("test_diff: OK\n");
    return 0;
}
