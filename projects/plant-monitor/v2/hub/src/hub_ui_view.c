#include "hub_ui_view.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define MAX_SENSOR_ROWS 3u /* rows 1..3 of the sensor list; row 4 is the overflow note */

static int put(const hub_oled_port_t *o, unsigned row, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static int put(const hub_oled_port_t *o, unsigned row, const char *fmt, ...) {
    char line[HUB_OLED_COLS + 1u];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof line, fmt, ap);   /* longer text is cut to the display width */
    va_end(ap);
    if (n < 0) line[0] = '\0';
    return o->show_line(o->ctx, row, line);
}

/* Last 6 characters of the id: "nw-0a1b2c3d4e5f" -> "3d4e5f". */
static void id_tail(const char *id, char out[7]) {
    size_t n = strlen(id);
    memcpy(out, id + (n >= 6u ? n - 6u : 0u), n >= 6u ? 6u : n);
    out[n >= 6u ? 6u : n] = '\0';
}

static int draw_home(const hub_oled_port_t *o, const hub_view_model_t *m) {
    int rc = 0;
    rc |= put(o, 0, "Nilwerk hub");
    rc |= put(o, 1, "Sensors: %u", (unsigned)pairing_count(m->pairing));
    rc |= put(o, 2, "Wi-Fi: %s", m->wifi_up ? "up" : "down");
    rc |= put(o, 3, "Clock: %s", m->clock_synced ? "synced" : "no time");
    rc |= put(o, 4, "Cloud: %s", m->claimed ? "claimed" : "not claimed");
    rc |= put(o, 5, "[Sensors]");
    return rc;
}

static int draw_list(const hub_oled_port_t *o, const hub_view_model_t *m) {
    int rc = 0;
    unsigned row = 1, shown = 0;
    unsigned total = (unsigned)pairing_count(m->pairing);
    rc |= put(o, 0, "Sensors %u/%u", total, (unsigned)HUB_MAX_SENSORS);
    for (int slot = 0; slot < (int)HUB_MAX_SENSORS && shown < MAX_SENSOR_ROWS; slot++) {
        const hub_sensor_t *e = pairing_get(m->pairing, slot);
        if (!e) continue;
        char tail[7], val[16];
        id_tail(e->sensor_id, tail);
        const hub_view_reading_t *r = &m->reading[slot];
        bool ok = r->moisture_present && r->moisture_centi >= 0 && r->moisture_centi <= 10000; /* out of range: no data */
        if (ui_format_reading(val, sizeof val, ok, ok ? (r->moisture_centi + 50) / 100 : 0, "%") < 0) strcpy(val, UI_NO_DATA_TEXT);
        rc |= put(o, row++, "%s %s", tail, val);
        shown++;
    }
    if (total > shown) rc |= put(o, row++, "+%u more", total - shown);
    while (row < HUB_OLED_ROWS - 1u) rc |= put(o, row++, "%s", "");
    rc |= put(o, 5, "[Pair]     [Back]");
    return rc;
}

static int draw_pair(const hub_oled_port_t *o) {
    int rc = 0;
    rc |= put(o, 0, "Pair a sensor");
    rc |= put(o, 1, "Hold its button");
    rc |= put(o, 2, "for 3 seconds");
    rc |= put(o, 3, "%s", "");
    rc |= put(o, 4, "%s", "");
    rc |= put(o, 5, "[Back]");
    return rc;
}

int hub_view_render(const hub_oled_port_t *oled, ui_state_t st, const hub_view_model_t *m) {
    if (!oled || !oled->show_line || !m || !m->pairing) return -1;
    int rc;
    switch (st) {
    case UI_HOME:        rc = draw_home(oled, m); break;
    case UI_SENSOR_LIST: rc = draw_list(oled, m); break;
    case UI_PAIR_MODE:   rc = draw_pair(oled); break;
    default:             return -1;
    }
    return rc == 0 ? 0 : -1;
}
