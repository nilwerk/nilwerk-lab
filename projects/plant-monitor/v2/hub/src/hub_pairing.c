#include "hub_pairing.h"

#include <string.h>

#include "hub_sensor_id.h"

void pairing_init(hub_pairing_t *p) {
    if (p) memset(p, 0, sizeof *p);
}

int pairing_slot_of(const hub_pairing_t *p, const char *sensor_id) {
    if (!p || !report_sensor_id_ok(sensor_id)) return -1;
    for (unsigned i = 0; i < HUB_MAX_SENSORS; i++) {
        if (p->slots[i].used && strcmp(p->slots[i].sensor_id, sensor_id) == 0) return (int)i;
    }
    return -1;
}

pair_result_t pairing_add(hub_pairing_t *p, const char *sensor_id) {
    if (!p || !report_sensor_id_ok(sensor_id)) return PAIR_ERR_INVALID;
    if (pairing_slot_of(p, sensor_id) >= 0) return PAIR_ERR_DUPLICATE;
    for (unsigned i = 0; i < HUB_MAX_SENSORS; i++) {
        if (!p->slots[i].used) {
            p->slots[i].used = true;
            p->slots[i].bonded = false;
            p->slots[i].base_set = false;
            memcpy(p->slots[i].sensor_id, sensor_id, HUB_SENSOR_ID_BUF); /* 15 chars + NUL */
            return PAIR_OK;
        }
    }
    return PAIR_ERR_FULL;
}

pair_result_t pairing_remove(hub_pairing_t *p, const char *sensor_id) {
    if (!p || !report_sensor_id_ok(sensor_id)) return PAIR_ERR_INVALID;
    int slot = pairing_slot_of(p, sensor_id);
    if (slot < 0) return PAIR_ERR_NOT_FOUND;
    memset(&p->slots[slot], 0, sizeof p->slots[slot]);
    return PAIR_OK;
}

pair_result_t pairing_set_bonded(hub_pairing_t *p, const char *sensor_id, bool bonded) {
    if (!p || !report_sensor_id_ok(sensor_id)) return PAIR_ERR_INVALID;
    int slot = pairing_slot_of(p, sensor_id);
    if (slot < 0) return PAIR_ERR_NOT_FOUND;
    p->slots[slot].bonded = bonded;
    return PAIR_OK;
}

pair_result_t pairing_set_base_set(hub_pairing_t *p, const char *sensor_id, bool base_set) {
    if (!p || !report_sensor_id_ok(sensor_id)) return PAIR_ERR_INVALID;
    int slot = pairing_slot_of(p, sensor_id);
    if (slot < 0) return PAIR_ERR_NOT_FOUND;
    p->slots[slot].base_set = base_set;
    return PAIR_OK;
}

bool pairing_is_base_set(const hub_pairing_t *p, const char *sensor_id) {
    int slot = pairing_slot_of(p, sensor_id);
    return slot >= 0 && p->slots[slot].base_set;
}

bool pairing_is_paired(const hub_pairing_t *p, const char *sensor_id) {
    return pairing_slot_of(p, sensor_id) >= 0;
}

bool pairing_is_bonded(const hub_pairing_t *p, const char *sensor_id) {
    int slot = pairing_slot_of(p, sensor_id);
    return slot >= 0 && p->slots[slot].bonded;
}

size_t pairing_count(const hub_pairing_t *p) {
    size_t n = 0;
    if (!p) return 0;
    for (unsigned i = 0; i < HUB_MAX_SENSORS; i++) {
        if (p->slots[i].used) n++;
    }
    return n;
}

const hub_sensor_t *pairing_get(const hub_pairing_t *p, int slot) {
    if (!p || slot < 0 || slot >= (int)HUB_MAX_SENSORS) return NULL;
    return p->slots[slot].used ? &p->slots[slot] : NULL;
}
