#include "procfs.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *procfs_read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t cap = 16384, len = 0;
    char *buf = malloc(cap);
    if (!buf) { fclose(f); return NULL; }
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (cap - len - 1 == 0) {
            cap *= 2;
            char *grown = realloc(buf, cap);
            if (!grown) { free(buf); fclose(f); return NULL; }
            buf = grown;
        }
    }
    fclose(f);
    buf[len] = '\0';
    return buf;
}

void lhi_trim(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) return;
    while (*src && isspace((unsigned char)*src)) src++;
    size_t len = strlen(src);
    while (len > 0 && isspace((unsigned char)src[len - 1])) len--;
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

int procfs_lookup(const char *text, const char *key, char *out, size_t out_size) {
    size_t key_len = strlen(key);
    const char *line = text;
    while (line && *line) {
        const char *eol = strchr(line, '\n');
        size_t line_len = eol ? (size_t)(eol - line) : strlen(line);
        if (line_len > key_len && strncmp(line, key, key_len) == 0) {
            const char *p = line + key_len;
            const char *end = line + line_len;
            while (p < end && (*p == ' ' || *p == '\t')) p++;
            if (p < end && *p == ':') {
                p++;
                while (p < end && (*p == ' ' || *p == '\t')) p++;
                size_t vlen = (size_t)(end - p);
                char tmp[1024];
                if (vlen >= sizeof(tmp)) vlen = sizeof(tmp) - 1;
                memcpy(tmp, p, vlen);
                tmp[vlen] = '\0';
                lhi_trim(out, out_size, tmp);
                return 1;
            }
        }
        line = eol ? eol + 1 : NULL;
    }
    return 0;
}
