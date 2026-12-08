/* LINUX Hardware Intelligence — CLI.
 *
 *   lhi              full text inventory + health report (the demo)
 *   lhi json         complete report as JSON
 *   lhi dashboard    real-time terminal dashboard (Ctrl+C to stop)
 *   lhi cpu|memory|gpu|storage|network|thermal|system   one section
 *   lhi baseline [file]     save a hardware baseline for change detection
 *   lhi changes [file]      compare current hardware against the baseline
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../engine/collector.h"
#include "../model.h"
#include "../platform/procfs.h"

#define LHI_VERSION "0.1.0"

static void fmt_bytes(unsigned long long bytes, char *out, size_t size) {
    const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double v = (double)bytes;
    int u = 0;
    while (v >= 1024.0 && u < 4) { v /= 1024.0; u++; }
    snprintf(out, size, "%.1f %s", v, units[u]);
}

static void print_system(const lhi_report *r) {
    printf("System\n");
    printf("  Hostname : %s\n", r->system.hostname);
    printf("  Distro   : %s\n", r->system.distro);
    printf("  Kernel   : %s (%s)\n", r->system.kernel_release, r->system.arch);
    printf("  Uptime   : %.0f s\n", r->system.uptime_seconds);
}

static void print_cpu(const lhi_report *r) {
    printf("CPU\n");
    printf("  Model    : %s\n", r->cpu.model_name);
    printf("  Vendor   : %s\n", r->cpu.vendor);
    printf("  Cores    : %d physical / %d logical\n", r->cpu.physical_cores, r->cpu.logical_processors);
    if (r->cpu.max_mhz > 0) printf("  Max freq : %.0f MHz\n", r->cpu.max_mhz);
    if (r->cpu.current_mhz > 0) printf("  Cur freq : %.0f MHz\n", r->cpu.current_mhz);
}

static void print_memory(const lhi_report *r) {
    unsigned long long used = r->memory.total_kb - r->memory.available_kb;
    double pct = r->memory.total_kb ? 100.0 * (double)used / (double)r->memory.total_kb : 0;
    printf("Memory\n");
    printf("  RAM      : %llu kB total, %llu kB available (%.1f%% used)\n",
           r->memory.total_kb, r->memory.available_kb, pct);
    printf("  Swap     : %llu kB total, %llu kB free\n", r->memory.swap_total_kb, r->memory.swap_free_kb);
}

static void print_gpu(const lhi_report *r) {
    printf("GPU (%d)\n", r->gpu_count);
    for (int i = 0; i < r->gpu_count; i++)
        printf("  %s — %s (driver: %s)\n", r->gpus[i].name, r->gpus[i].vendor,
               r->gpus[i].driver[0] ? r->gpus[i].driver : "unknown");
}

static void print_storage(const lhi_report *r) {
    printf("Storage (%d)\n", r->disk_count);
    for (int i = 0; i < r->disk_count; i++) {
        char size[32];
        fmt_bytes(r->disks[i].size_bytes, size, sizeof(size));
        printf("  /dev/%s — %s, %s, %s, SMART: %s\n", r->disks[i].name, r->disks[i].model,
               r->disks[i].type, size, r->disks[i].smart_status);
    }
}

static void print_network(const lhi_report *r) {
    printf("Network (%d)\n", r->netif_count);
    for (int i = 0; i < r->netif_count; i++)
        printf("  %s — %s, %s%s, driver: %s\n", r->netifs[i].name, r->netifs[i].mac,
               r->netifs[i].state, r->netifs[i].is_wireless ? " (wireless)" : "",
               r->netifs[i].driver[0] ? r->netifs[i].driver : "unknown");
}

static void print_thermal(const lhi_report *r) {
    printf("Thermals (%d)\n", r->thermal_count);
    for (int i = 0; i < r->thermal_count; i++)
        printf("  %s — %.1f °C\n", r->thermals[i].name, r->thermals[i].temp_celsius);
}

static void print_full(const lhi_report *r) {
    printf("LINUX Hardware Intelligence — hardware inventory & health report\n");
    printf("==================================================================\n");
    print_system(r);
    print_cpu(r);
    print_memory(r);
    print_gpu(r);
    print_storage(r);
    print_network(r);
    print_thermal(r);
    printf("PCI devices: %d, USB devices: %d\n", r->pci_count, r->usb_count);
}

static volatile sig_atomic_t g_stop = 0;
static void on_sigint(int sig) { (void)sig; g_stop = 1; }

static int dashboard(void) {
    signal(SIGINT, on_sigint);
    while (!g_stop) {
        lhi_report r;
        lhi_collect_all(&r);
        printf("\033[H\033[J");
        printf("LINUX Hardware Intelligence — live dashboard (Ctrl+C to stop)\n\n");
        print_system(&r);
        print_cpu(&r);
        print_memory(&r);
        print_thermal(&r);
        print_storage(&r);
        fflush(stdout);
        sleep(2);
    }
    printf("\n");
    return 0;
}

static const char *baseline_path(const char *arg) {
    if (arg) return arg;
    const char *home = getenv("HOME");
    static char path[512];
    snprintf(path, sizeof(path), "%s/.lhi-baseline", home ? home : ".");
    return path;
}

static int baseline(const char *arg) {
    lhi_report r;
    lhi_collect_all(&r);
    static char keys[512][160];
    int n = lhi_inventory_keys(&r, keys, 512);
    const char *path = baseline_path(arg);
    FILE *f = fopen(path, "w");
    if (!f) { perror("baseline"); return 1; }
    for (int i = 0; i < n; i++) fprintf(f, "%s\n", keys[i]);
    fclose(f);
    printf("Baseline saved: %d devices -> %s\n", n, path);
    return 0;
}

static int changes(const char *arg) {
    const char *path = baseline_path(arg);
    char *text = procfs_read_file(path);
    if (!text) {
        printf("No baseline found at %s. Run: lhi baseline\n", path);
        return 1;
    }
    static char base[512][160];
    int nb = 0;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line && nb < 512; line = strtok_r(NULL, "\n", &save))
        snprintf(base[nb++], 160, "%s", line);
    free(text);
    lhi_report r;
    lhi_collect_all(&r);
    static char cur[512][160];
    int nc = lhi_inventory_keys(&r, cur, 512);
    static char out[65536];
    int diff = lhi_diff_keys(base, nb, cur, nc, out, sizeof(out));
    if (diff == 0) printf("No hardware changes since baseline.\n");
    else printf("%d hardware change(s) since baseline:\n%s", diff, out);
    return 0;
}

int main(int argc, char **argv) {
    const char *cmd = argc > 1 ? argv[1] : "report";
    lhi_report r;
    if (strcmp(cmd, "dashboard") == 0) return dashboard();
    if (strcmp(cmd, "baseline") == 0) return baseline(argc > 2 ? argv[2] : NULL);
    if (strcmp(cmd, "changes") == 0) return changes(argc > 2 ? argv[2] : NULL);
    if (strcmp(cmd, "--version") == 0 || strcmp(cmd, "version") == 0) {
        printf("lhi %s\n", LHI_VERSION);
        return 0;
    }
    lhi_collect_all(&r);
    if (strcmp(cmd, "json") == 0) {
        char *json = lhi_report_to_json(&r);
        fputs(json, stdout);
        free(json);
    } else if (strcmp(cmd, "cpu") == 0) print_cpu(&r);
    else if (strcmp(cmd, "memory") == 0) print_memory(&r);
    else if (strcmp(cmd, "gpu") == 0) print_gpu(&r);
    else if (strcmp(cmd, "storage") == 0) print_storage(&r);
    else if (strcmp(cmd, "network") == 0) print_network(&r);
    else if (strcmp(cmd, "thermal") == 0) print_thermal(&r);
    else if (strcmp(cmd, "system") == 0) print_system(&r);
    else if (strcmp(cmd, "report") == 0) print_full(&r);
    else {
        fprintf(stderr, "unknown command: %s\n", cmd);
        fprintf(stderr, "usage: lhi [report|json|dashboard|cpu|memory|gpu|storage|network|thermal|system|baseline|changes|version]\n");
        return 2;
    }
    return 0;
}
