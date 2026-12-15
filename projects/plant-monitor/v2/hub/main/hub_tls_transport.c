#include "hub_tls_transport.h"

#include <stdbool.h>
#include <string.h>

#include "esp_http_client.h"
#include "hub_http_policy.h"
#include "nw_ingest_ca.h"   /* the one pinned CA (v1 firmware/components/upload), same PEM as v1 */

#define HUB_HTTP_TIMEOUT_MS 15000

typedef struct {
    char  *buf;
    size_t cap;      /* bytes that may be stored */
    size_t len;
    bool   overflow;
} rx_t;

static esp_err_t on_event(esp_http_client_event_t *evt)
{
    rx_t *rx = (rx_t *)evt->user_data;
    if (evt->event_id == HTTP_EVENT_ON_DATA && rx && rx->buf && evt->data_len > 0) {
        if (rx->len + (size_t)evt->data_len > rx->cap) {
            rx->overflow = true;
        } else {
            memcpy(rx->buf + rx->len, evt->data, (size_t)evt->data_len);
            rx->len += (size_t)evt->data_len;
        }
    }
    return ESP_OK;
}

/* One HTTPS POST. Returns the HTTP status, or -1 when the policy refuses or there is no response. */
static int https_post(const char *url, const char *bearer_token, const char *body, size_t body_len,
                      char *resp, size_t resp_cap, size_t *resp_len)
{
    if (resp_len) *resp_len = 0;
    if (!hub_url_https_ok(url) || !body || body_len == 0) return -1;     /* TLS only, no plaintext fallback */
    if (!hub_pin_pem_ok(NW_INGEST_CA_PEM)) return -1;                    /* empty pin: refuse, no bundle fallback (ADR-004) */

    char auth[160];
    if (bearer_token && hub_bearer_header(auth, sizeof auth, bearer_token) < 0) return -1;

    rx_t rx = { .buf = resp, .cap = (resp && resp_cap > 0) ? resp_cap - 1u : 0u, .len = 0, .overflow = false };
    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .transport_type = HTTP_TRANSPORT_OVER_SSL,
        .cert_pem = NW_INGEST_CA_PEM,                 /* pinned CA only: the sole trust anchor, no certificate bundle */
        .timeout_ms = HUB_HTTP_TIMEOUT_MS,
        .disable_auto_redirect = true,                /* a redirect would carry the token to another host */
        .event_handler = on_event,
        .user_data = &rx,
    };
    esp_http_client_handle_t h = esp_http_client_init(&cfg);
    if (!h) return -1;
    int status = -1;
    esp_http_client_set_header(h, "Content-Type", "application/json");
    if (bearer_token) esp_http_client_set_header(h, "Authorization", auth);
    esp_http_client_set_post_field(h, body, (int)body_len);
    if (esp_http_client_perform(h) == ESP_OK) status = esp_http_client_get_status_code(h);
    esp_http_client_cleanup(h);
    memset(auth, 0, sizeof auth);
    if (resp_len) *resp_len = rx.overflow ? resp_cap : rx.len;   /* resp_cap: too long, the claim client refuses it */
    return status;
}

static int ingest_post_tls(void *ctx, const char *url, const char *bearer_token, const char *body, size_t body_len)
{
    (void)ctx;
    if (!bearer_token) return -1;
    return https_post(url, bearer_token, body, body_len, NULL, 0, NULL);
}

static int claim_post_tls(void *ctx, const char *url, const char *body, size_t body_len,
                          char *resp, size_t resp_cap, size_t *resp_len)
{
    (void)ctx;
    return https_post(url, NULL, body, body_len, resp, resp_cap, resp_len);
}

const ingest_transport_t hub_tls_ingest_transport = { ingest_post_tls, NULL };
const claim_transport_t hub_tls_claim_transport = { claim_post_tls, NULL };
