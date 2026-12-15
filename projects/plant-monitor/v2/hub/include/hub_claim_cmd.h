/* Serial "claim <claim_token>" command (V2 plan 7.4, ADR-019 step 5, A-220 console).
 * The claim token comes from the app (POST /claim-token) and is typed or pasted on the USB console.
 * [assumption: this is how the claim token reaches the hub in V2; a BLE or app path is V2.1.]
 * The reply never contains the token. Pure C. */
#ifndef HUB_CLAIM_CMD_H
#define HUB_CLAIM_CMD_H

#include <stddef.h>

#include "hub_claim.h"

#define HUB_CLAIM_CMD_MAX_LINE (6u + HUB_CLAIM_TOKEN_MAX) /* "claim " + token */

typedef struct {
    const claim_transport_t *transport;
    const hub_token_store_t *store;
    const char *base_url;   /* "https://host", from the build config; no secret */
    const char *hub_hw_id;  /* the hub's own "nw-" id */
    const char *fw;
    bool store_ready;       /* hub_nvs_tokens_init succeeded; false (default) refuses the claim before the token is spent */
} hub_claim_ctx_t;

/* True when the line starts with the word "claim" (so the caller knows which handler to use). */
bool hub_claim_cmd_is_claim(const char *line);

/* Handles "claim <token>". Writes "ok claimed <n> sensors" or "err <reason>" into reply
 * (>= 48 bytes). resp is the scratch buffer for the answer body (>= 1024 advised). Returns the claim result;
 * CLAIM_ERR_ARG for a malformed line or an unset URL. */
claim_result_t hub_claim_cmd_handle(const hub_claim_ctx_t *ctx, const hub_pairing_t *pairing, const char *line,
                                    char *resp, size_t resp_cap, char *reply, size_t reply_cap);

#endif
