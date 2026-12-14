/*
 * V2 plant sensor: serial pair command on the local UART (A-215 item 5, A-215 (2)).
 * Reads bytes from a UART port, splits lines and feeds each complete line to
 * pairing_serial_line(). Host-testable: the UART sits behind uart_port_t, so the tests use a fake.
 * The CH571F UART driver (SDK) is NOT in this file. Serial is local only (ADR-019 pairing step 1).
 */
#ifndef NWR_UART_PAIR_H
#define NWR_UART_PAIR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "pairing.h"

#define UART_PAIR_LINE_MAX 32u /* longer lines are dropped whole, never split */

typedef struct {
    void *ctx;
    /* Sets the baud rate. Returns 0 on success. */
    int (*set_baud)(void *ctx, uint32_t baud);
    /* Non-blocking read of one byte. Returns 1 with *out set, 0 when no byte is waiting, < 0 on error. */
    int (*read_byte)(void *ctx, uint8_t *out);
} uart_port_t;

typedef struct {
    char   buf[UART_PAIR_LINE_MAX];
    size_t len;
    bool   overflow; /* the current line is longer than the buffer: drop it at its end */
} uart_pair_t;

/* Sets the UART to PAIR_SERIAL_BAUD (115200, A-215 item 5). Returns 0 on success, -1 if the port refuses. */
int uart_pair_init(uart_pair_t *u, const uart_port_t *port);

/* Reads every byte waiting, without blocking. Returns true if a pair command was accepted. */
bool uart_pair_poll(uart_pair_t *u, const uart_port_t *port, pairing_t *p, uint32_t now_ms);

#endif /* NWR_UART_PAIR_H */
