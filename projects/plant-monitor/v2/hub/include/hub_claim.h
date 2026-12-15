/* Hub claim client and per-sensor token store (V2 plan 7.4, ADR-019 step 5, ADR-019a decision 4,
 * A-232 option a: ONE POST /device-claim returns one device token per paired sensor).
 * Contract: openapi.yaml /device-claim with `sensors` (Sana, 7.7, PR #370): the request carries
 * hw_id, claim_token, fw and sensors[] (the paired nw- ids); the 200 answer carries device_token (hub)
 * and sensors[] = [{hw_id, device_token}], tokens 64 lower-case hex, shown once.
 * Tokens are stored under the sensor's hw_id and used as the bearer for that sensor's posts.
 * Pure C, no ESP-IDF: the HTTPS call and the NVS store sit behind interfaces. */
#ifndef HUB_CLAIM_H
#define HUB_CLAIM_H

#include <stdbool.h>
#include <stddef.h>

#include "hub_pairing.h"

#define HUB_TOKEN_HEX_LEN 64u
#define HUB_TOKEN_BUF (HUB_TOKEN_HEX_LEN + 1u)
#define HUB_CLAIM_BODY_MAX 640u
#define HUB_CLAIM_TOKEN_MAX 128u /* chars of the user's claim token */
#define HUB_FW_MAX 32u           /* openapi: fw maxLength 32 */

/* Token store, keyed by hw_id ("nw-" + 12 hex = 15 chars, the NVS key limit). */
typedef struct {
    int (*put)(void *ctx, const char *hw_id, const char *token);                 /* 0 on success */
    int (*get)(void *ctx, const char *hw_id, char *token_out, size_t cap);       /* 0 on success, < 0 when absent */
    void *ctx;
} hub_token_store_t;

typedef struct {
    /* HTTPS POST of a JSON body, no bearer (the claim token is in the body). Writes the response body
     * into resp (cap bytes) and its length into *resp_len. Returns the HTTP status, or < 0 when there
     * was no response. Must use TLS for url. */
    int (*post)(void *ctx, const char *url, const char *body, size_t body_len,
                char *resp, size_t resp_cap, size_t *resp_len);
    void *ctx;
} claim_transport_t;

typedef enum {
    CLAIM_OK = 0,
    CLAIM_ERR_ARG,          /* bad argument, bad hub id, claim token or fw */
    CLAIM_ERR_INSECURE,     /* url is not https:// */
    CLAIM_ERR_NO_SENSORS,   /* nothing paired: claim with sensors makes no sense (A-232) */
    CLAIM_ERR_TRANSPORT,    /* no answer or 5xx: the claim token may be unused, retry */
    CLAIM_ERR_CLAIM_TOKEN,  /* 401 claim_token_invalid: ask the app for a new claim token */
    CLAIM_ERR_DEVICE_OWNED, /* 409 device_owned: the owner must release the device first. Whole claim refused */
    CLAIM_ERR_REJECTED,     /* 400, 413 and other non-200 answers: do not retry the same request */
    CLAIM_ERR_BAD_RESPONSE, /* 200, but the answer does not match the request: nothing is stored */
    CLAIM_ERR_STORE,        /* the token store refused a write: the claim token is spent, release and claim again */
} claim_result_t;

/* True when s is exactly 64 lower-case hex digits. */
bool hub_token_ok(const char *s);

/* Claims the hub and every paired sensor in one call. On CLAIM_OK the hub token is stored under hub_hw_id
 * and each sensor token under its hw_id. The answer is fully checked before anything is stored: same
 * sensors as sent, each exactly once, tokens well formed and all different. resp is a caller buffer
 * (>= 1024 bytes advised) for the answer body. */
claim_result_t hub_claim_run(const claim_transport_t *tr, const hub_token_store_t *store, const char *url,
                             const char *hub_hw_id, const char *claim_token, const char *fw,
                             const hub_pairing_t *pairing, char *resp, size_t resp_cap);

#endif
