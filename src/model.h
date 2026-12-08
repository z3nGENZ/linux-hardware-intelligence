/* Unified data model for LINUX Hardware Intelligence.
 *
 * Every collector fills part of this structure; the engine, JSON
 * serializer, dashboard and change detection all read only this model,
 * never /proc or /sys directly.
 */
#ifndef LHI_MODEL_H
#define LHI_MODEL_H

#define LHI_MAX_GPUS 8
#define LHI_MAX_DISKS 24
#define LHI_MAX_NETIFS 24
#define LHI_MAX_THERMALS 32
#define LHI_MAX_PCI 128
#define LHI_MAX_USB 64

typedef struct {
    char hostname[128];
    char kernel_release[128];
    char kernel_version[256];
    char distro[256];
    char arch[32];
    double uptime_seconds;
} lhi_system;

typedef struct {
    char model_name[256];
    char vendor[64];
    int physical_cores;
    int logical_processors;
    double max_mhz;
    double current_mhz;
} lhi_cpu;

typedef struct {
    unsigned long long total_kb, free_kb, available_kb, buffers_kb, cached_kb;
    unsigned long long swap_total_kb, swap_free_kb;
} lhi_memory;

typedef struct {
    char name[256];      /* human readable, from PCI database when known */
    char vendor[64];     /* intel / amd / nvidia / other */
    unsigned int vendor_id, device_id;
    char driver[128];
    char drm_card[32];
} lhi_gpu;

typedef struct {
    char name[64];       /* sda, nvme0n1 */
    char model[128];
    char type[16];       /* SSD / HDD / NVMe */
    unsigned long long size_bytes;
    char smart_status[32]; /* PASSED / FAILED / unknown / unavailable */
} lhi_disk;

typedef struct {
    char name[32];
    char mac[32];
    char state[16];      /* up / down / unknown */
    char driver[64];
    long long speed_mbps; /* -1 when unknown */
    int is_wireless;
} lhi_netif;

typedef struct {
    char name[96];
    double temp_celsius; /* -1000.0 when unreadable */
} lhi_thermal;

typedef struct {
    char address[16];    /* 0000:00:1f.3 */
    unsigned int vendor_id, device_id, class_id;
    char vendor_name[128];
    char device_name[256];
} lhi_pci_device;

typedef struct {
    char bus_id[16];
    unsigned int vendor_id, product_id;
    char product[256];
    char manufacturer[128];
} lhi_usb_device;

typedef struct {
    lhi_system system;
    lhi_cpu cpu;
    lhi_memory memory;
    lhi_gpu gpus[LHI_MAX_GPUS]; int gpu_count;
    lhi_disk disks[LHI_MAX_DISKS]; int disk_count;
    lhi_netif netifs[LHI_MAX_NETIFS]; int netif_count;
    lhi_thermal thermals[LHI_MAX_THERMALS]; int thermal_count;
    lhi_pci_device pci[LHI_MAX_PCI]; int pci_count;
    lhi_usb_device usb[LHI_MAX_USB]; int usb_count;
} lhi_report;

#endif /* LHI_MODEL_H */
