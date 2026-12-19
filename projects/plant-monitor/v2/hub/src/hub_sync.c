/* Hub sync (V2 plan 7.4). FR-D03 (BLE link to the paired sensor), ADR-019 step 4 (the stored
 * sensor_id is the one the hub reads and posts) and step 5 (token per sensor, see TODO below). */
#include "hub_sync.h"

#include <string.h>

#include "hub_claim.h"
#include "hub_link.h"
#include "hub_poll.h"
#include "hub_sensor_id.h"

bool sync_is_retryable(sync_result_t r) {
    return r == SYNC_NO_DATA || r == SYNC_ERR_LINK || r == SYNC_ERR_NOT_SYNCED || r == SYNC_ERR_RETRY;
}

static sync_result_t map_ingest(ingest_result_t r) {
    switch (r) {
    case INGEST_OK:                 return SYNC_OK;
    case INGEST_ERR_TRANSPORT:      return SYNC_ERR_RETRY;
    case INGEST_ERR_AUTH:           return SYNC_ERR_AUTH;
    case INGEST_ERR_DEVICE_MISMATCH:return SYNC_ERR_DEVICE_MISMATCH;
    case INGEST_ERR_HTTP:           return SYNC_ERR_REJECTED;
    case INGEST_ERR_INSECURE:       return SYNC_ERR_REJECTED;
    case INGEST_ERR_NO_TOKEN:       return SYNC_ERR_AUTH;
    case INGEST_ERR_ARG:            return SYNC_ERR_ARG;
    }
    return SYNC_ERR_ARG;
}

sync_result_t hub_sync_post_batch(const ingest_client_t *client, const char *sensor_id,
                                  const hub_sample_t *samples, size_t n_samples,
                                  const char *trigger, const char *fw, uint32_t sent_at,
                                  char *scratch, size_t scratch_cap) {
    if (!client || !samples || n_samples == 0 || !trigger || !fw || !scratch || scratch_cap == 0)
        return SYNC_ERR_ARG;
    if (!report_sensor_id_ok(sensor_id)) return SYNC_ERR_ARG; /* ADR-019a decision 2: every post names the sensor */

    hub_report_t rep = { sent_at, trigger, fw, samples, n_samples, false, 0, sensor_id };
    int len = report_json_encode(scratch, scratch_cap, &rep);
    if (len < 0) {
        /* The encoder refuses a clock below 2023-11-14: no SNTP sync yet, keep buffering. */
        if (sent_at < HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;
        for (size_t i = 0; i < n_samples; i++) {
            if (samples[i].ts < HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;
        }
        return SYNC_ERR_ARG;
    }
    return map_ingest(ingest_post(client, scratch, (size_t)len));
}

/* hub_sync_poll_sensor posts with the token inside `client`. Per-sensor tokens (ADR-019 step 5, A-232):
 * hub_claim_run stores one token per sensor from POST /device-claim, and hub_sync_poll_sensor_tok below
 * takes each sensor's own token from the store. A shared token gets 403 device_mismatch for the second sensor. */
sync_result_t hub_sync_poll_sensor(const hub_port_t *port, const ingest_client_t *client,
                                   hub_pairing_t *pairing, int slot, const char *fw,
                                   char *scratch, size_t scratch_cap) {
    if (!port || !client || !pairing || !fw || !scratch || scratch_cap == 0) return SYNC_ERR_ARG;
    const hub_sensor_t *e = pairing_get(pairing, slot);
    if (!e || !port->ble.read_line || !port->ble.write_ack || !port->ble.write_base || !port->ble.read_seq_now) return SYNC_ERR_ARG;

    /* ADR-019 step 1 (sample clock base): the hub writes the sample clock base once, at the first connection.
     * The sensor keeps it in flash and refuses any later write. */
    if (!e->base_set) {
        uint32_t now = port->clock.unix_now ? port->clock.unix_now(port->clock.ctx) : 0u;
        if (now < HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;
        uint32_t seq_now = 0u;
        if (port->ble.read_seq_now(port->ble.ctx, e->sensor_id, &seq_now) != 0) return SYNC_ERR_LINK;
        if (seq_now > 0xFFFFFFu) return SYNC_ERR_LINK;     /* out of range: the sensor's record is not usable */
        uint64_t offset = (uint64_t)seq_now * 900u;        /* ADR formula: base = hub_now - seq_now * 900 */
        if ((uint64_t)now < offset + HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;
        uint32_t base = (uint32_t)(now - offset);
        int w = port->ble.write_base(port->ble.ctx, e->sensor_id, base);
        if (w == 1) return SYNC_ERR_BASE_REFUSED;          /* not retryable: the sensor holds a base */
        if (w != 0) return SYNC_ERR_LINK;                   /* link error: base not set, try again */
        if (pairing_set_base_set(pairing, e->sensor_id, true) != PAIR_OK) return SYNC_ERR_ARG;
    }

    /* FR-D03 / ADR-019 step 1: the bonded, encrypted link to the paired sensor; its oldest unacked sample. */
    char line[HUB_LINK_MAX_BYTES + 1];
    char peer[HUB_SENSOR_ID_BUF];
    peer[0] = '\0';
    int n = port->ble.read_line(port->ble.ctx, e->sensor_id, line, sizeof line, peer);
    if (n == 0) return SYNC_NO_DATA;
    if (n < 0) return SYNC_ERR_LINK;
    /* Identity: the bonded peer must be the stored sensor. Otherwise nothing is sent or acked. */
    if (strcmp(peer, e->sensor_id) != 0) return SYNC_ERR_LINK;

    uint32_t ts = 0;
    hub_readings_t readings;
    if (hub_link_parse(line, &ts, &readings) != 0) return SYNC_ERR_LINK;
    if (ts < HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;   /* the sensor's time is not usable yet */

    uint32_t now = port->clock.unix_now ? port->clock.unix_now(port->clock.ctx) : 0u;
    if (now < HUB_UNIX_TS_MIN) return SYNC_ERR_NOT_SYNCED;  /* sent_at needs SNTP */
    hub_sample_t s = { ts, readings };
    sync_result_t r = hub_sync_post_batch(client, e->sensor_id, &s, 1, "scheduled", fw, now, scratch, scratch_cap);
    if (r != SYNC_OK) return r;                             /* no ack: the sensor keeps the sample */

    /* Ack-after-ingest: only a 2xx from the cloud lets the sensor drop this sample. */
    if (port->ble.write_ack(port->ble.ctx, e->sensor_id, ts) != 0) return SYNC_ERR_LINK;
    return SYNC_OK;
}

sync_result_t hub_sync_poll_sensor_tok(const hub_port_t *port, const hub_token_store_t *store,
                                       const char *url, ingest_transport_t transport,
                                       hub_pairing_t *pairing, int slot, const char *fw,
                                       char *scratch, size_t scratch_cap) {
    if (!port || !store || !store->get || !pairing || !url) return SYNC_ERR_ARG;
    const hub_sensor_t *e = pairing_get(pairing, slot);
    if (!e) return SYNC_ERR_ARG;
    char tok[HUB_TOKEN_BUF];
    memset(tok, 0, sizeof tok);
    if (store->get(store->ctx, e->sensor_id, tok, sizeof tok) != 0 || !hub_token_ok(tok)) {
        memset(tok, 0, sizeof tok);
        return SYNC_ERR_NO_TOKEN;                           /* this sensor's token, never another's */
    }
    ingest_client_t client;
    ingest_result_t ir = ingest_init(&client, url, tok, transport);
    sync_result_t r = (ir == INGEST_OK) ? hub_sync_poll_sensor(port, &client, pairing, slot, fw, scratch, scratch_cap)
                                         : map_ingest(ir);
    memset(tok, 0, sizeof tok);
    return r;
}

/* Enables a paired slot (its first poll is due at once) and disables a freed one. */
static void poll_sync_slots(hub_poll_t *poll, const hub_pairing_t *pairing, uint32_t now) {
    for (int i = 0; i < (int)HUB_MAX_SENSORS; i++) {
        const bool paired = pairing_get(pairing, i) != NULL;
        if (paired && !poll->enabled[i]) poll_enable(poll, i, now);
        else if (!paired) poll_disable(poll, i);
    }
}

int hub_sync_poll_tick(hub_poll_t *poll, const hub_port_t *port, const hub_token_store_t *store, const char *url,
                       ingest_transport_t transport, hub_pairing_t *pairing, uint32_t now, const char *fw,
                       char *scratch, size_t scratch_cap, sync_result_t *out) {
    if (!poll || !pairing || !out) return -1;
    poll_sync_slots(poll, pairing, now);
    const int slot = poll_next_due(poll, now);
    if (slot < 0) return -1;
    *out = hub_sync_poll_sensor_tok(port, store, url, transport, pairing, slot, fw, scratch, scratch_cap);
    poll_mark_polled(poll, slot, now);
    return slot;
}
