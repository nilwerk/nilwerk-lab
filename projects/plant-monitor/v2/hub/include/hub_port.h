/* Hub port layer (V2 plan 7.4, FR-D03, ADR-019 steps 4 and 5). Pure C, no ESP-IDF.
 * Each hardware side is a small interface: the ESP-IDF adapter (BLE central, bonded read per A-233, Wi-Fi, TLS
 * transport, OLED, touch, SNTP) implements it on the dev board; host tests pass fakes.
 * The adapters are NOT written in this round (no ESP-IDF in the sandbox, no bench). */
#ifndef HUB_PORT_H
#define HUB_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hub_pairing.h"
#include "hub_ui_fsm.h"

typedef struct {
    /* BLE central (FR-D03, ADR-019 step 4, ADR-019 Amendment 14 Dec): connect to the paired sensor
     * over the bonded, encrypted link and read the readings characteristic into buf (NUL-terminated).
     * The sensor returns its oldest unacknowledged sample. peer_id (HUB_SENSOR_ID_BUF bytes) is filled
     * by the adapter with the id of the device the bonded link is connected to. The hub refuses a read
     * whose peer is not the stored sensor_id (ADR-019a decision 2: identity from the bond, not a field
     * in the object). Returns the length (> 0), 0 when the sensor is not in range or has no sample,
     * or < 0 on a link error. */
    int (*read_line)(void *ctx, const char *sensor_id, char *buf, size_t cap, char *peer_id);
    /* Pairing read (A-226/A-233): scan for a sensor in pair mode, bond with it, then do an encrypted,
     * bonded read of the readings characteristic and fill id_out (HUB_SENSOR_ID_BUF bytes) with the
     * sensor's nw- id. Nothing is advertised and there is no NUS. Returns 0 when id_out is filled over a
     * link that is encrypted and bonded (the adapter guarantees this), 1 when the link could not be
     * encrypted or bonded (the hub refuses), 2 when no sensor answered in the pair window, < 0 on a link error. */
    int (*pair_read_id)(void *ctx, char *id_out);
    /* Drops the bond made by the last pair_read_id (the hub did not keep that peer). May be NULL. */
    void (*forget_bond)(void *ctx);
    /* Base handshake (ADR-019 step 1): the sensor's seq_now, the seq its next sample gets.
     * Returns 0 and sets *seq_now, or < 0 on a link error. */
    int (*read_seq_now)(void *ctx, const char *sensor_id, uint32_t *seq_now);
    /* Writes the sample clock base once, at the first connection, base = hub_now - seq_now * 900.
     * Returns 0 when written, 1 when the sensor refuses because a base is already set, < 0 on a link error. */
    int (*write_base)(void *ctx, const char *sensor_id, uint32_t base);
    /* Writes the ack for the sample with this ts. The hub calls it only after ingest succeeded.
     * Returns 0 on success. */
    int (*write_ack)(void *ctx, const char *sensor_id, uint32_t ts);
    void *ctx;
} hub_ble_port_t;

typedef struct {
    /* Wi-Fi station. join() takes SSID and passphrase from the git-ignored local config. */
    int  (*join)(void *ctx, const char *ssid, const char *passphrase);
    bool (*is_up)(void *ctx);
    void *ctx;
} hub_wifi_port_t;

typedef struct {
    /* One text line on the OLED. Returns 0 on success. */
    int (*show_line)(void *ctx, unsigned row, const char *text);
    void *ctx;
} hub_oled_port_t;

typedef struct {
    /* Touch controller. Returns 1 and sets *ev when a named-button event is pending, else 0. */
    int (*poll)(void *ctx, ui_event_t *ev);
    void *ctx;
} hub_touch_port_t;

typedef struct {
    /* SNTP wall clock in unix seconds, 0 until the first successful sync (ADR-019a decision 2). */
    uint32_t (*unix_now)(void *ctx);
    void *ctx;
} hub_clock_port_t;

typedef struct {
    hub_ble_port_t   ble;
    hub_wifi_port_t  wifi;
    hub_oled_port_t  oled;
    hub_touch_port_t touch;
    hub_clock_port_t clock;
} hub_port_t;

#endif
