#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "collector.h"

/* Minimal growable string buffer + JSON escaping. */
typedef struct { char *buf; size_t len, cap; } sbuf;

static void sb_put(sbuf *s, const char *text) {
    size_t n = strlen(text);
    if (s->len + n + 1 > s->cap) {
        while (s->len + n + 1 > s->cap) s->cap = s->cap ? s->cap * 2 : 4096;
        s->buf = realloc(s->buf, s->cap);
    }
    memcpy(s->buf + s->len, text, n);
    s->len += n;
    s->buf[s->len] = '\0';
}

static void sb_fmt(sbuf *s, const char *fmt, ...) {
    char tmp[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    sb_put(s, tmp);
}

static void sb_str(sbuf *s, const char *value) {
    sb_put(s, "\"");
    for (const char *p = value; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '"' || c == '\\') { char e[3] = {'\\', (char)c, 0}; sb_put(s, e); }
        else if (c < 0x20) { char e[8]; snprintf(e, sizeof(e), "\\u%04x", c); sb_put(s, e); }
        else { char e[2] = {(char)c, 0}; sb_put(s, e); }
    }
    sb_put(s, "\"");
}

static void kv_str(sbuf *s, const char *key, const char *value, int comma) {
    sb_put(s, "\""); sb_put(s, key); sb_put(s, "\": ");
    sb_str(s, value);
    if (comma) sb_put(s, ", ");
}

char *lhi_report_to_json(const lhi_report *r) {
    sbuf s = {0};
    sb_put(&s, "{\n  \"tool\": \"LINUX Hardware Intelligence\",\n");
    sb_put(&s, "  \"system\": {");
    kv_str(&s, "hostname", r->system.hostname, 1);
    kv_str(&s, "distro", r->system.distro, 1);
    kv_str(&s, "kernel", r->system.kernel_release, 1);
    kv_str(&s, "arch", r->system.arch, 1);
    sb_fmt(&s, "\"uptime_seconds\": %.0f},\n", r->system.uptime_seconds);
    sb_put(&s, "  \"cpu\": {");
    kv_str(&s, "model", r->cpu.model_name, 1);
    kv_str(&s, "vendor", r->cpu.vendor, 1);
    sb_fmt(&s, "\"physical_cores\": %d, \"logical_processors\": %d, \"max_mhz\": %.1f, \"current_mhz\": %.1f},\n",
           r->cpu.physical_cores, r->cpu.logical_processors, r->cpu.max_mhz, r->cpu.current_mhz);
    sb_fmt(&s, "  \"memory\": {\"total_kb\": %llu, \"available_kb\": %llu, \"free_kb\": %llu, \"swap_total_kb\": %llu, \"swap_free_kb\": %llu},\n",
           r->memory.total_kb, r->memory.available_kb, r->memory.free_kb,
           r->memory.swap_total_kb, r->memory.swap_free_kb);
    sb_put(&s, "  \"gpus\": [");
    for (int i = 0; i < r->gpu_count; i++) {
        const lhi_gpu *g = &r->gpus[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "name", g->name, 1);
        kv_str(&s, "vendor", g->vendor, 1);
        kv_str(&s, "driver", g->driver, 1);
        sb_fmt(&s, "\"vendor_id\": \"0x%04x\", \"device_id\": \"0x%04x\"}", g->vendor_id, g->device_id);
    }
    sb_put(&s, "],\n  \"disks\": [");
    for (int i = 0; i < r->disk_count; i++) {
        const lhi_disk *d = &r->disks[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "name", d->name, 1);
        kv_str(&s, "model", d->model, 1);
        kv_str(&s, "type", d->type, 1);
        kv_str(&s, "smart", d->smart_status, 1);
        sb_fmt(&s, "\"size_bytes\": %llu}", d->size_bytes);
    }
    sb_put(&s, "],\n  \"network\": [");
    for (int i = 0; i < r->netif_count; i++) {
        const lhi_netif *n = &r->netifs[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "name", n->name, 1);
        kv_str(&s, "mac", n->mac, 1);
        kv_str(&s, "state", n->state, 1);
        kv_str(&s, "driver", n->driver, 1);
        sb_fmt(&s, "\"speed_mbps\": %lld, \"wireless\": %s}", n->speed_mbps, n->is_wireless ? "true" : "false");
    }
    sb_put(&s, "],\n  \"thermals\": [");
    for (int i = 0; i < r->thermal_count; i++) {
        const lhi_thermal *t = &r->thermals[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "name", t->name, 1);
        sb_fmt(&s, "\"celsius\": %.1f}", t->temp_celsius);
    }
    sb_put(&s, "],\n  \"pci\": [");
    for (int i = 0; i < r->pci_count; i++) {
        const lhi_pci_device *d = &r->pci[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "address", d->address, 1);
        kv_str(&s, "vendor", d->vendor_name, 1);
        kv_str(&s, "device", d->device_name, 1);
        sb_fmt(&s, "\"vendor_id\": \"0x%04x\", \"device_id\": \"0x%04x\", \"class\": \"0x%04x\"}",
               d->vendor_id, d->device_id, d->class_id);
    }
    sb_put(&s, "],\n  \"usb\": [");
    for (int i = 0; i < r->usb_count; i++) {
        const lhi_usb_device *d = &r->usb[i];
        sb_put(&s, i ? ", {" : "{");
        kv_str(&s, "bus", d->bus_id, 1);
        kv_str(&s, "product", d->product, 1);
        kv_str(&s, "manufacturer", d->manufacturer, 1);
        sb_fmt(&s, "\"vendor_id\": \"0x%04x\", \"product_id\": \"0x%04x\"}", d->vendor_id, d->product_id);
    }
    sb_put(&s, "]\n}\n");
    return s.buf;
}
