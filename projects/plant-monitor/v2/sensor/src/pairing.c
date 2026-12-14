/* V2 plant sensor: pairing state machine. See pairing.h for the contract. */
#include "pairing.h"

#include <stddef.h>

/* Unsigned subtraction keeps the elapsed time correct across the uint32 wrap. */
static uint32_t elapsed(uint32_t from_ms, uint32_t to_ms)
{
    return to_ms - from_ms;
}

static void enter_pair_mode(pairing_t *p, uint32_t now_ms)
{
    p->state = PAIR_MODE;
    p->window_start_ms = now_ms;
}

static void check_hold(pairing_t *p, uint32_t now_ms)
{
    if (p->held && !p->hold_fired && elapsed(p->down_ms, now_ms) >= PAIR_HOLD_MS) {
        p->hold_fired = true;
        enter_pair_mode(p, now_ms);
    }
}

void sensor_pairing_init(pairing_t *p, bool has_bond)
{
    p->has_bond = has_bond;
    p->state = has_bond ? PAIR_BONDED : PAIR_IDLE;
    p->held = false;
    p->hold_fired = false;
    p->down_ms = 0u;
    p->window_start_ms = 0u;
}

void pairing_button_down(pairing_t *p, uint32_t now_ms)
{
    p->held = true;
    p->hold_fired = false;
    p->down_ms = now_ms;
}

void pairing_button_up(pairing_t *p, uint32_t now_ms)
{
    check_hold(p, now_ms);
    p->held = false;
    p->hold_fired = false;
}

void pairing_tick(pairing_t *p, uint32_t now_ms)
{
    if (p->state == PAIR_MODE && elapsed(p->window_start_ms, now_ms) >= PAIR_WINDOW_MS) {
        p->state = p->has_bond ? PAIR_BONDED : PAIR_IDLE;
    }
    check_hold(p, now_ms);
}

bool pairing_serial_line(pairing_t *p, const char *line, uint32_t now_ms)
{
    static const char cmd[] = "PAIR";
    size_t n = 0;

    if (line == NULL) {
        return false;
    }
    while (line[n] != '\0' && line[n] != '\r' && line[n] != '\n') {
        n++;
    }
    if (n != sizeof(cmd) - 1u) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        char c = line[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        if (c != cmd[i]) {
            return false;
        }
    }
    enter_pair_mode(p, now_ms);
    return true;
}

bool pairing_hub_paired(pairing_t *p)
{
    if (p->state != PAIR_MODE) {
        return false;
    }
    p->state = PAIR_PAIRED;
    return true;
}

bool pairing_bond_stored(pairing_t *p)
{
    if (p->state != PAIR_PAIRED) {
        return false;
    }
    p->state = PAIR_BONDED;
    p->has_bond = true;
    return true;
}
