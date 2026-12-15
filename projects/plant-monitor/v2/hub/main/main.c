/* V2 hub app, ESP32-S3 (A-211). Skeleton only: the pure-C hub logic from ../src is linked unchanged.
 * STUBBED (not wired): BLE pairing (encrypted, bonded read of the readings characteristic, A-233; no NUS), Wi-Fi and the TLS ingest transport (ingest_transport_t),
 * OLED and touch (hub_ui_fsm is not driven), SNTP sync, and the serial pair command handler. */
#include <stdio.h>

#include "esp_log.h"
#include "hub_pairing.h"

static const char *TAG = "hub";

void app_main(void)
{
    hub_pairing_t pairing;
    pairing_init(&pairing);

    ESP_LOGI(TAG, "hub start: %u sensors paired, pair serial command at %u baud",
             (unsigned)pairing_count(&pairing), (unsigned)HUB_PAIR_SERIAL_BAUD);
}
