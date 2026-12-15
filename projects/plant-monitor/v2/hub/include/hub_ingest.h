/* Hub ingest client: POST of reading JSON to the cloud ingest over TLS (V2 plan 7.4, A-192, A-193).
 * The TLS transport sits behind ingest_transport_t. This round has only the interface and a
 * host fake; the ESP-IDF TLS transport is NOT written yet (needs the dev board).
 * The bearer token is read from a git-ignored config file by the port layer and is never
 * stored in the repo. Pure C, no ESP-IDF. */
#ifndef HUB_INGEST_H
#define HUB_INGEST_H

#include <stddef.h>

typedef struct {
    /* Returns the HTTP status of the response (2xx = accepted), or a negative value when the
     * request never got a response. Must use TLS for url. */
    int (*post)(void *ctx, const char *url, const char *bearer_token, const char *body,
                size_t body_len);
    void *ctx;
} ingest_transport_t;

typedef struct {
    const char        *url;
    const char        *token;
    ingest_transport_t transport;
} ingest_client_t;

typedef enum {
    INGEST_OK = 0,
    INGEST_ERR_ARG,
    INGEST_ERR_INSECURE,  /* url is not https:// (plain HTTP is refused) */
    INGEST_ERR_NO_TOKEN,  /* token missing or still the REPLACE_ME placeholder */
    INGEST_ERR_TRANSPORT, /* no response, or 5xx: retry later */
    INGEST_ERR_AUTH,      /* 401 token_invalid or token_revoked (ADR-019a decision 5) */
    INGEST_ERR_DEVICE_MISMATCH, /* 403 device_mismatch: token's hw_id is not the body sensor_id */
    INGEST_ERR_HTTP,      /* other non-2xx: 400, 413, 426 (ADR-019a decision 5), do not retry */
} ingest_result_t;

ingest_result_t ingest_init(ingest_client_t *c, const char *url, const char *token,
                            ingest_transport_t transport);
ingest_result_t ingest_post(const ingest_client_t *c, const char *body, size_t body_len);

#endif
