#include "hub_claim_cmd.h"

#include <stdio.h>
#include <string.h>

#include "hub_http_policy.h"

bool hub_claim_cmd_is_claim(const char *line) {
    if (!line) return false;
    while (*line == ' ' || *line == '\t') line++;
    return strncmp(line, "claim", 5) == 0 && (line[5] == '\0' || line[5] == ' ' || line[5] == '\t' || line[5] == '\r' || line[5] == '\n');
}

static const char *why(claim_result_t r) {
    switch (r) {
    case CLAIM_OK:               return "ok";
    case CLAIM_ERR_ARG:          return "bad_arguments";
    case CLAIM_ERR_INSECURE:     return "url_not_https";
    case CLAIM_ERR_NO_SENSORS:   return "no_sensors_paired";
    case CLAIM_ERR_TRANSPORT:    return "no_answer_retry";
    case CLAIM_ERR_CLAIM_TOKEN:  return "claim_token_invalid";
    case CLAIM_ERR_DEVICE_OWNED: return "device_owned";
    case CLAIM_ERR_REJECTED:     return "rejected";
    case CLAIM_ERR_BAD_RESPONSE: return "bad_answer";
    case CLAIM_ERR_STORE:        return "token_store_failed";
    }
    return "error";
}

claim_result_t hub_claim_cmd_handle(const hub_claim_ctx_t *ctx, const hub_pairing_t *pairing, const char *line,
                                    char *resp, size_t resp_cap, char *reply, size_t reply_cap) {
    if (!reply || reply_cap < 48u) return CLAIM_ERR_ARG;
    reply[0] = '\0';
    claim_result_t r = CLAIM_ERR_ARG;
    char token[HUB_CLAIM_TOKEN_MAX + 1u];
    char url[160];
    token[0] = '\0';
    if (ctx && ctx->transport && ctx->store && pairing && line && resp) {
        size_t len = strlen(line);
        if (len <= HUB_CLAIM_CMD_MAX_LINE + 2u) {                 /* + CR LF */
            while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n' || line[len - 1] == ' ' || line[len - 1] == '\t')) len--;
            while (len > 0 && (*line == ' ' || *line == '\t')) { line++; len--; }
            if (len > 6u && memcmp(line, "claim ", 6) == 0) {
                size_t tl = len - 6u;
                const char *t = line + 6;
                while (tl > 0 && *t == ' ') { t++; tl--; }
                if (tl > 0 && tl <= HUB_CLAIM_TOKEN_MAX) {
                    memcpy(token, t, tl);
                    token[tl] = '\0';
                    if (!ctx->store_ready) r = CLAIM_ERR_STORE;      /* no store: the one-time claim token must not be spent */
                    else if (hub_join_url(url, sizeof url, ctx->base_url, "/device-claim") < 0) r = CLAIM_ERR_INSECURE;
                    else r = hub_claim_run(ctx->transport, ctx->store, url, ctx->hub_hw_id, token, ctx->fw, pairing, resp, resp_cap);
                }
            }
        }
    }
    memset(token, 0, sizeof token);                                /* the reply and logs never carry it */
    if (r == CLAIM_OK) snprintf(reply, reply_cap, "ok claimed %u sensors", (unsigned)pairing_count(pairing));
    else snprintf(reply, reply_cap, "err %s", why(r));
    return r;
}
