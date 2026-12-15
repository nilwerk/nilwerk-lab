/* HTTPS policy for the hub transports (V2 plan 7.4, A-192, A-193, ADR-019 step 5): the pure checks that sit
 * in front of the ESP-IDF TLS transport (main/hub_tls_transport.c), so they are host-tested.
 * TLS only, no plaintext fallback. Pure C, no ESP-IDF. */
#ifndef HUB_HTTP_POLICY_H
#define HUB_HTTP_POLICY_H

#include <stdbool.h>
#include <stddef.h>

/* True for "https://" + a non-empty host, no blanks or control characters, no user info ("user@host"),
 * and not a REPLACE_ME placeholder. */
bool hub_url_https_ok(const char *url);

/* Writes "Bearer <token>" into out. Returns the length, or -1 when the token is empty, has a character
 * outside [A-Za-z0-9._~+/=-] (so no CR, LF or blank can be injected into the header), is a REPLACE
 * placeholder, or does not fit. */
int hub_bearer_header(char *out, size_t cap, const char *token);

/* base + path into out ("https://host" + "/ingest"); a trailing "/" on base is dropped.
 * Returns the length, or -1 when base fails hub_url_https_ok, path does not start with '/', or it does not fit. */
int hub_join_url(char *out, size_t cap, const char *base, const char *path);

/* True when pem is a non-empty PEM certificate ("-----BEGIN CERTIFICATE-----" ... "-----END CERTIFICATE-----").
 * The TLS transport sends nothing when this is false: the pinned CA is the only trust anchor (ADR-004, ADR-019),
 * there is no fallback to the ESP-IDF certificate bundle. */
bool hub_pin_pem_ok(const char *pem);

#endif
