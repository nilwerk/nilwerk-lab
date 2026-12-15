/* Serial pair command handler (V2 plan 7.4, A-220 console is USB-Serial/JTAG, A-226/A-233 pairing read).
 * One text line in, one text line out. The line is "pair". The hub then runs the bonded pairing read
 * through the port, validates the id the sensor returned and stores it. Pure C, no ESP-IDF. */
#ifndef HUB_PAIR_CMD_H
#define HUB_PAIR_CMD_H

#include <stddef.h>

#include "hub_pairing.h"
#include "hub_port.h"

#define HUB_PAIR_CMD_MAX_LINE 32u /* longer lines are refused, not truncated */

typedef enum {
    PCMD_OK = 0,
    PCMD_ERR_ARG,        /* NULL argument, or the reply buffer is too small */
    PCMD_ERR_UNKNOWN,    /* not the "pair" command, or a line that is too long */
    PCMD_ERR_NO_ADAPTER, /* the port has no pairing read */
    PCMD_ERR_TIMEOUT,    /* no sensor answered in the pair window */
    PCMD_ERR_LINK,       /* link error during the pairing read */
    PCMD_ERR_NOT_BONDED, /* the link was not encrypted and bonded: refused (A-191) */
    PCMD_ERR_BAD_ID,     /* the sensor's id is not nw- + 12 lower-case hex (A-226) */
    PCMD_ERR_DUPLICATE,  /* already paired */
    PCMD_ERR_FULL,       /* HUB_MAX_SENSORS reached */
} pcmd_result_t;

/* Handles one console line (CR and LF are trimmed). Writes one reply line without newline to reply:
 * "ok nw-..." or "err <reason>". *ui_ev is set to UI_EV_PAIR_DONE or UI_EV_PAIR_TIMEOUT when the UI
 * should move, else to -1. ui_ev may be NULL. */
pcmd_result_t hub_pair_cmd_handle(const hub_port_t *port, hub_pairing_t *pairing, const char *line,
                                  char *reply, size_t reply_cap, int *ui_ev);

#endif
