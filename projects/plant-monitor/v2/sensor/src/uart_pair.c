/* V2 plant sensor: serial pair command reader. See uart_pair.h. */
#include "uart_pair.h"

#include <stddef.h>

static void end_line(uart_pair_t *u, pairing_t *p, uint32_t now_ms, bool *accepted)
{
    if (!u->overflow && u->len > 0u) {
        u->buf[u->len] = '\0';
        if (pairing_serial_line(p, u->buf, now_ms)) {
            *accepted = true;
        }
    }
    u->len = 0u;
    u->overflow = false;
}

int uart_pair_init(uart_pair_t *u, const uart_port_t *port)
{
    if (u == NULL || port == NULL || port->set_baud == NULL || port->read_byte == NULL) {
        return -1;
    }
    u->len = 0u;
    u->overflow = false;
    return port->set_baud(port->ctx, PAIR_SERIAL_BAUD) == 0 ? 0 : -1;
}

bool uart_pair_poll(uart_pair_t *u, const uart_port_t *port, pairing_t *p, uint32_t now_ms)
{
    bool accepted = false;
    uint8_t c;

    if (u == NULL || port == NULL || p == NULL) {
        return false;
    }
    while (port->read_byte(port->ctx, &c) == 1) {
        if (c == '\r' || c == '\n') {
            end_line(u, p, now_ms, &accepted); /* CRLF: the second byte gives an empty line, ignored */
        } else if (u->len < UART_PAIR_LINE_MAX - 1u) {
            u->buf[u->len++] = (char)c;
        } else {
            u->overflow = true;
        }
    }
    return accepted;
}
