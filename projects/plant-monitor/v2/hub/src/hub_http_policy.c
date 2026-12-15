#include "hub_http_policy.h"

#include <stdio.h>
#include <string.h>

bool hub_url_https_ok(const char *url) {
    if (!url || strncmp(url, "https://", 8) != 0 || url[8] == '\0') return false;
    if (strstr(url, "REPLACE") != NULL) return false;
    const char *host = url + 8;
    for (const char *c = host; *c; c++) {
        if ((unsigned char)*c <= 0x20 || (unsigned char)*c == 0x7f) return false;
    }
    size_t host_len = strcspn(host, "/?#");
    if (host_len == 0) return false;
    for (size_t i = 0; i < host_len; i++) {
        if (host[i] == '@') return false;      /* user info can hide the real host */
    }
    return true;
}

static bool token_char_ok(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '.' || c == '_' || c == '~' || c == '+' || c == '/' || c == '=' || c == '-';
}

int hub_bearer_header(char *out, size_t cap, const char *token) {
    if (!out || cap == 0 || !token || token[0] == '\0') return -1;
    if (strncmp(token, "REPLACE", 7) == 0) return -1;
    for (const char *c = token; *c; c++) {
        if (!token_char_ok(*c)) return -1;
    }
    int n = snprintf(out, cap, "Bearer %s", token);
    if (n < 0 || (size_t)n >= cap) { out[0] = '\0'; return -1; }
    return n;
}

int hub_join_url(char *out, size_t cap, const char *base, const char *path) {
    if (!out || cap == 0 || !hub_url_https_ok(base) || !path || path[0] != '/') return -1;
    size_t bl = strlen(base);
    while (bl > 0 && base[bl - 1] == '/') bl--;
    if (bl <= 8) return -1;                    /* nothing but "https://" and slashes */
    int n = snprintf(out, cap, "%.*s%s", (int)bl, base, path);
    if (n < 0 || (size_t)n >= cap) { out[0] = '\0'; return -1; }
    return n;
}

bool hub_pin_pem_ok(const char *pem) {
    static const char b[] = "-----BEGIN CERTIFICATE-----";
    static const char e[] = "-----END CERTIFICATE-----";
    if (!pem || strncmp(pem, b, sizeof b - 1u) != 0) return false;
    return strstr(pem + sizeof b - 1u, e) != NULL;
}
