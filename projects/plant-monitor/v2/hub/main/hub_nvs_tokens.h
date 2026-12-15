/* NVS-backed token store for the hub (ADR-019 step 5, A-232): one device token per hw_id.
 * ESP-IDF only. The logic behind it (hub_claim, hub_sync) is host-tested with a fake store.
 * SECURITY: tokens sit in PLAINTEXT NVS (no NVS encryption, no flash encryption on the dev kit).
 * That is weaker than a production security level and is Arsany's decision (firmware rule 11). */
#ifndef HUB_NVS_TOKENS_H
#define HUB_NVS_TOKENS_H

#include "esp_err.h"
#include "hub_claim.h"

/* Initialises NVS flash (erases it once when the partition has no free pages or a new version). */
esp_err_t hub_nvs_tokens_init(void);

/* The store for hub_claim_run and hub_sync_poll_sensor_tok. Key = hw_id ("nw-" + 12 hex = 15 chars). */
extern const hub_token_store_t hub_nvs_token_store;

#endif
