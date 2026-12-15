/* ESP-IDF TLS transports for the hub (V2 plan 7.4, A-192, A-193, ADR-019 step 5): esp_http_client over TLS with
 * the PINNED CA (nw_ingest_ca.h, ADR-004: the only trust anchor; no certificate bundle, no insecure option, no
 * redirects, no plaintext fallback; an empty pin refuses the send). A real handshake needs a correct clock (SNTP is a stub). The URL, header and token checks are in hub_http_policy (host-tested); this file is only the
 * glue to esp_http_client and is NOT run on hardware yet. */
#ifndef HUB_TLS_TRANSPORT_H
#define HUB_TLS_TRANSPORT_H

#include "hub_claim.h"
#include "hub_ingest.h"

/* POST /ingest with the per-sensor token as bearer. Returns the HTTP status or < 0 when there was no response. */
extern const ingest_transport_t hub_tls_ingest_transport;
/* POST /device-claim without a bearer; the answer body goes into resp. */
extern const claim_transport_t hub_tls_claim_transport;

#endif
