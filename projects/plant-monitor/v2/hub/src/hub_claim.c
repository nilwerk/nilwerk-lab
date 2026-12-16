/* Hub claim client (V2 plan 7.4, ADR-019 step 5, A-232 option a). See hub_claim.h for the contract. */
#include "hub_claim.h"

#include <stdio.h>
#include <string.h>

#include "hub_sensor_id.h"

bool hub_token_ok(const char *s) {
    if (!s || strlen(s) != HUB_TOKEN_HEX_LEN) return false;
    for (size_t i = 0; i < HUB_TOKEN_HEX_LEN; i++) {
        char c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

static bool url_is_https(const char *url) {
    return url && strncmp(url, "https://", 8) == 0 && url[8] != '\0';
}

/* claim token: base64url-like, no quote or backslash, so it can go into the JSON body unescaped. */
static bool claim_token_ok(const char *t) {
    if (!t) return false;
    size_t n = strlen(t);
    if (n == 0 || n > HUB_CLAIM_TOKEN_MAX) return false;
    for (size_t i = 0; i < n; i++) {
        char c = t[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '='))
            return false;
    }
    return true;
}

static bool fw_ok(const char *f) {
    if (!f) return false;
    size_t n = strlen(f);
    if (n == 0 || n > HUB_FW_MAX) return false;
    for (size_t i = 0; i < n; i++) {
        char c = f[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '+'))
            return false;
    }
    return true;
}

/* ---- minimal strict JSON reader for the claim answer ------------------------------------------ */

typedef struct { const char *p; const char *end; } cur_t;

static void ws(cur_t *c) {
    while (c->p < c->end && (*c->p == ' ' || *c->p == '\t' || *c->p == '\n' || *c->p == '\r')) c->p++;
}

/* Reads a string; *s and *n span the raw text between the quotes. *esc is set when a backslash occurs. */
static bool rd_str(cur_t *c, const char **s, size_t *n, bool *esc) {
    if (c->p >= c->end || *c->p != '"') return false;
    c->p++;
    *s = c->p;
    *esc = false;
    while (c->p < c->end && *c->p != '"') {
        if ((unsigned char)*c->p < 0x20) return false;
        if (*c->p == '\\') {
            *esc = true;
            c->p++;
            if (c->p >= c->end) return false;
        }
        c->p++;
    }
    if (c->p >= c->end) return false;
    *n = (size_t)(c->p - *s);
    c->p++;
    return true;
}

static bool skip_value(cur_t *c, int depth) {
    if (depth > 6) return false;
    ws(c);
    if (c->p >= c->end) return false;
    if (*c->p == '"') {
        const char *s; size_t n; bool e;
        return rd_str(c, &s, &n, &e);
    }
    if (*c->p == '{' || *c->p == '[') {
        char close = (*c->p == '{') ? '}' : ']';
        bool obj = (*c->p == '{');
        c->p++;
        ws(c);
        if (c->p < c->end && *c->p == close) { c->p++; return true; }
        for (;;) {
            ws(c);
            if (obj) {
                const char *s; size_t n; bool e;
                if (!rd_str(c, &s, &n, &e)) return false;
                ws(c);
                if (c->p >= c->end || *c->p != ':') return false;
                c->p++;
            }
            if (!skip_value(c, depth + 1)) return false;
            ws(c);
            if (c->p >= c->end) return false;
            if (*c->p == ',') { c->p++; continue; }
            if (*c->p == close) { c->p++; return true; }
            return false;
        }
    }
    const char *st = c->p;                       /* number, true, false, null */
    while (c->p < c->end && *c->p != ',' && *c->p != '}' && *c->p != ']' && *c->p != ' ' && *c->p != '\n' && *c->p != '\r' && *c->p != '\t') c->p++;
    return c->p > st;
}

static bool key_is(const char *s, size_t n, const char *k) {
    return strlen(k) == n && memcmp(s, k, n) == 0;
}

/* Copies a plain (escape-free) string of exactly want_len chars into out (want_len + 1 bytes). */
static bool cap_str(cur_t *c, char *out, size_t want_len) {
    const char *s; size_t n; bool e;
    if (!rd_str(c, &s, &n, &e) || e || n != want_len) return false;
    memcpy(out, s, n);
    out[n] = '\0';
    return true;
}

typedef struct {
    char hub_token[HUB_TOKEN_BUF];
    bool have_hub;
    char tokens[HUB_MAX_SENSORS][HUB_TOKEN_BUF];
    bool got[HUB_MAX_SENSORS]; /* by pairing slot */
    size_t n_sensors;
} answer_t;

static bool parse_sensor(cur_t *c, const hub_pairing_t *pairing, answer_t *a) {
    char hw[HUB_SENSOR_ID_BUF] = {0};
    char tok[HUB_TOKEN_BUF] = {0};
    bool have_hw = false, have_tok = false;
    ws(c);
    if (c->p >= c->end || *c->p != '{') return false;
    c->p++;
    ws(c);
    if (c->p < c->end && *c->p == '}') return false;
    for (;;) {
        const char *k; size_t kn; bool e;
        ws(c);
        if (!rd_str(c, &k, &kn, &e) || e) return false;
        ws(c);
        if (c->p >= c->end || *c->p != ':') return false;
        c->p++;
        ws(c);
        if (key_is(k, kn, "hw_id")) {
            if (have_hw || !cap_str(c, hw, 15u)) return false;
            have_hw = true;
        } else if (key_is(k, kn, "device_token")) {
            if (have_tok || !cap_str(c, tok, HUB_TOKEN_HEX_LEN)) return false;
            have_tok = true;
        } else if (!skip_value(c, 3)) {
            return false;
        }
        ws(c);
        if (c->p >= c->end) return false;
        if (*c->p == ',') { c->p++; continue; }
        if (*c->p == '}') { c->p++; break; }
        return false;
    }
    if (!have_hw || !have_tok || !report_sensor_id_ok(hw) || !hub_token_ok(tok)) return false;
    int slot = pairing_slot_of(pairing, hw);      /* only sensors that were sent are accepted */
    if (slot < 0 || a->got[slot]) return false;   /* unknown sensor, or the same sensor twice */
    memcpy(a->tokens[slot], tok, HUB_TOKEN_BUF);
    a->got[slot] = true;
    a->n_sensors++;
    return true;
}

static bool parse_answer(const char *text, size_t len, const hub_pairing_t *pairing, answer_t *a) {
    cur_t c = { text, text + len };
    bool have_sensors = false;
    ws(&c);
    if (c.p >= c.end || *c.p != '{') return false;
    c.p++;
    for (;;) {
        const char *k; size_t kn; bool e;
        ws(&c);
        if (!rd_str(&c, &k, &kn, &e) || e) return false;
        ws(&c);
        if (c.p >= c.end || *c.p != ':') return false;
        c.p++;
        ws(&c);
        if (key_is(k, kn, "device_token")) {
            if (a->have_hub || !cap_str(&c, a->hub_token, HUB_TOKEN_HEX_LEN)) return false;
            a->have_hub = true;
        } else if (key_is(k, kn, "sensors")) {
            if (have_sensors || c.p >= c.end || *c.p != '[') return false;
            have_sensors = true;
            c.p++;
            ws(&c);
            if (c.p < c.end && *c.p == ']') { c.p++; }
            else for (;;) {
                if (!parse_sensor(&c, pairing, a)) return false;
                ws(&c);
                if (c.p >= c.end) return false;
                if (*c.p == ',') { c.p++; continue; }
                if (*c.p == ']') { c.p++; break; }
                return false;
            }
        } else if (!skip_value(&c, 1)) {
            return false;
        }
        ws(&c);
        if (c.p >= c.end) return false;
        if (*c.p == ',') { c.p++; continue; }
        if (*c.p == '}') { c.p++; break; }
        return false;
    }
    ws(&c);
    return c.p == c.end && have_sensors && a->have_hub;
}

static int build_body(char *buf, size_t cap, const char *hub_hw_id, const char *claim_token, const char *fw,
                      const hub_pairing_t *pairing) {
    int n = snprintf(buf, cap, "{\"hw_id\":\"%s\",\"claim_token\":\"%s\",\"fw\":\"%s\",\"sensors\":[", hub_hw_id, claim_token, fw);
    if (n < 0 || (size_t)n >= cap) return -1;
    size_t off = (size_t)n;
    bool first = true;
    for (int i = 0; i < (int)HUB_MAX_SENSORS; i++) {
        const hub_sensor_t *e = pairing_get(pairing, i);
        if (!e) continue;
        n = snprintf(buf + off, cap - off, "%s\"%s\"", first ? "" : ",", e->sensor_id);
        if (n < 0 || (size_t)n >= cap - off) return -1;
        off += (size_t)n;
        first = false;
    }
    n = snprintf(buf + off, cap - off, "]}");
    if (n < 0 || (size_t)n >= cap - off) return -1;
    return (int)(off + (size_t)n);
}

claim_result_t hub_claim_run(const claim_transport_t *tr, const hub_token_store_t *store, const char *url,
                             const char *hub_hw_id, const char *claim_token, const char *fw,
                             const hub_pairing_t *pairing, char *resp, size_t resp_cap) {
    if (!tr || !tr->post || !store || !store->put || !pairing || !resp || resp_cap < 64u) return CLAIM_ERR_ARG;
    if (!url_is_https(url)) return CLAIM_ERR_INSECURE;    /* TLS only, no plaintext fallback */
    if (!report_sensor_id_ok(hub_hw_id) || !claim_token_ok(claim_token) || !fw_ok(fw)) return CLAIM_ERR_ARG;
    if (pairing_count(pairing) == 0) return CLAIM_ERR_NO_SENSORS;
    if (pairing_slot_of(pairing, hub_hw_id) >= 0) return CLAIM_ERR_ARG;  /* openapi: sensors do not include the hub's own id */

    char body[HUB_CLAIM_BODY_MAX];
    int blen = build_body(body, sizeof body, hub_hw_id, claim_token, fw, pairing);
    if (blen < 0) return CLAIM_ERR_ARG;

    size_t rlen = 0;
    int status = tr->post(tr->ctx, url, body, (size_t)blen, resp, resp_cap, &rlen);
    memset(body, 0, sizeof body);                         /* the body holds the claim token */
    if (status < 0 || status >= 500) return CLAIM_ERR_TRANSPORT;
    if (status == 401) return CLAIM_ERR_CLAIM_TOKEN;
    if (status == 409) return CLAIM_ERR_DEVICE_OWNED;
    if (status != 200) return CLAIM_ERR_REJECTED;
    if (rlen >= resp_cap) return CLAIM_ERR_BAD_RESPONSE;
    resp[rlen] = '\0';

    answer_t a;
    memset(&a, 0, sizeof a);
    claim_result_t out = CLAIM_ERR_BAD_RESPONSE;
    if (parse_answer(resp, rlen, pairing, &a) && a.n_sensors == pairing_count(pairing) && hub_token_ok(a.hub_token)) {
        /* One token per sensor and all different: a shared token would break device_mismatch (ADR-019a decision 4). */
        bool distinct = true;
        for (int i = 0; i < (int)HUB_MAX_SENSORS && distinct; i++) {
            if (!a.got[i]) continue;
            if (strcmp(a.tokens[i], a.hub_token) == 0) distinct = false;
            for (int j = i + 1; j < (int)HUB_MAX_SENSORS; j++)
                if (a.got[j] && strcmp(a.tokens[i], a.tokens[j]) == 0) distinct = false;
        }
        if (distinct) {
            out = CLAIM_OK;
            if (store->put(store->ctx, hub_hw_id, a.hub_token) != 0) out = CLAIM_ERR_STORE;
            for (int i = 0; i < (int)HUB_MAX_SENSORS && out == CLAIM_OK; i++) {
                const hub_sensor_t *e = pairing_get(pairing, i);
                if (e && store->put(store->ctx, e->sensor_id, a.tokens[i]) != 0) out = CLAIM_ERR_STORE;
            }
        }
    }
    memset(&a, 0, sizeof a);
    memset(resp, 0, resp_cap);                            /* the answer holds every token */
    return out;
}
