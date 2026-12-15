#include "hub_ingest.h"

#include <stdbool.h>
#include <string.h>

static const char kHttpsPrefix[] = "https://";
static const char kPlaceholder[] = "REPLACE";

static bool url_is_https(const char *url) {
    return url && strncmp(url, kHttpsPrefix, sizeof kHttpsPrefix - 1) == 0 &&
           url[sizeof kHttpsPrefix - 1] != '\0';
}

static bool token_ok(const char *token) {
    return token && token[0] != '\0' && strncmp(token, kPlaceholder, sizeof kPlaceholder - 1) != 0;
}

ingest_result_t ingest_init(ingest_client_t *c, const char *url, const char *token,
                            ingest_transport_t transport) {
    if (!c || !transport.post) return INGEST_ERR_ARG;
    if (!url_is_https(url)) return INGEST_ERR_INSECURE;
    if (!token_ok(token)) return INGEST_ERR_NO_TOKEN;
    c->url = url;
    c->token = token;
    c->transport = transport;
    return INGEST_OK;
}

ingest_result_t ingest_post(const ingest_client_t *c, const char *body, size_t body_len) {
    /* Checked again on every post: the client may have been changed after init. */
    if (!c || !c->transport.post || !body || body_len == 0) return INGEST_ERR_ARG;
    if (!url_is_https(c->url)) return INGEST_ERR_INSECURE;
    if (!token_ok(c->token)) return INGEST_ERR_NO_TOKEN;
    int status = c->transport.post(c->transport.ctx, c->url, c->token, body, body_len);
    if (status < 0 || status >= 500) return INGEST_ERR_TRANSPORT; /* no answer, or cloud down: retry */
    if (status >= 200 && status < 300) return INGEST_OK;
    if (status == 401) return INGEST_ERR_AUTH;
    if (status == 403) return INGEST_ERR_DEVICE_MISMATCH;
    return INGEST_ERR_HTTP; /* 400, 413, 426: the request itself is refused, a retry repeats it */
}
