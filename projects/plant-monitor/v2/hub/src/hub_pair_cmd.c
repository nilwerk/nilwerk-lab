#include "hub_pair_cmd.h"

#include <stdio.h>
#include <string.h>

#include "hub_sensor_id.h"

static pcmd_result_t reply_err(char *reply, size_t cap, pcmd_result_t r, const char *why) {
    int n = snprintf(reply, cap, "err %s", why);
    if (n < 0 || (size_t)n >= cap) return PCMD_ERR_ARG;
    return r;
}

pcmd_result_t hub_pair_cmd_handle(const hub_port_t *port, hub_pairing_t *pairing, const char *line,
                                  char *reply, size_t reply_cap, int *ui_ev) {
    if (ui_ev) *ui_ev = -1;
    if (!reply || reply_cap < 40u) return PCMD_ERR_ARG;
    reply[0] = '\0';
    if (!port || !pairing || !line) return reply_err(reply, reply_cap, PCMD_ERR_ARG, "arg");

    /* Trim blanks, CR and LF. A line over the limit is refused whole. */
    size_t len = strlen(line);
    if (len > HUB_PAIR_CMD_MAX_LINE) return reply_err(reply, reply_cap, PCMD_ERR_UNKNOWN, "unknown_command");
    while (len > 0 && (*line == ' ' || *line == '\t')) { line++; len--; }
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n' || line[len - 1] == ' ' || line[len - 1] == '\t')) len--;
    if (len != 4u || memcmp(line, "pair", 4u) != 0)
        return reply_err(reply, reply_cap, PCMD_ERR_UNKNOWN, "unknown_command");
    if (!port->ble.pair_read_id) return reply_err(reply, reply_cap, PCMD_ERR_NO_ADAPTER, "no_ble_adapter");

    char id[HUB_SENSOR_ID_BUF];
    memset(id, 0, sizeof id);
    int rc = port->ble.pair_read_id(port->ble.ctx, id);
    if (rc == 2) {
        if (ui_ev) *ui_ev = UI_EV_PAIR_TIMEOUT;
        return reply_err(reply, reply_cap, PCMD_ERR_TIMEOUT, "no_sensor_in_pair_window");
    }
    if (rc < 0) return reply_err(reply, reply_cap, PCMD_ERR_LINK, "link_error");
    if (rc != 0) return reply_err(reply, reply_cap, PCMD_ERR_NOT_BONDED, "link_not_encrypted_or_bonded");

    /* The id comes from the peer: check the format before it is stored or printed (A-226, ADR-019a decision 2). */
    /* An id with no NUL inside the buffer is refused whole, never truncated into a valid-looking id. */
    if (id[HUB_SENSOR_ID_BUF - 1] != '\0' || !report_sensor_id_ok(id)) {
        if (port->ble.forget_bond) port->ble.forget_bond(port->ble.ctx);
        return reply_err(reply, reply_cap, PCMD_ERR_BAD_ID, "bad_sensor_id");
    }
    pair_result_t pr = pairing_add(pairing, id);
    if (pr == PAIR_ERR_DUPLICATE) return reply_err(reply, reply_cap, PCMD_ERR_DUPLICATE, "already_paired");
    if (pr == PAIR_ERR_FULL) {
        if (port->ble.forget_bond) port->ble.forget_bond(port->ble.ctx); /* the hub does not keep this bond */
        return reply_err(reply, reply_cap, PCMD_ERR_FULL, "hub_full");
    }
    if (pr != PAIR_OK) return reply_err(reply, reply_cap, PCMD_ERR_BAD_ID, "bad_sensor_id");
    /* The adapter only returns 0 over an encrypted, bonded link, so the bond flag is set here (A-191). */
    (void)pairing_set_bonded(pairing, id, true);
    if (ui_ev) *ui_ev = UI_EV_PAIR_DONE;
    int n = snprintf(reply, reply_cap, "ok %s", id);
    return (n > 0 && (size_t)n < reply_cap) ? PCMD_OK : PCMD_ERR_ARG;
}
