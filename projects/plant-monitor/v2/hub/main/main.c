/* V2 hub app, ESP32-S3 (A-211). The pure-C hub logic from ../src is linked unchanged.
 * Wired here: the USB-Serial/JTAG console (A-220) with the "pair" command (hub_pair_cmd) and the
 * "claim <token>" command (hub_claim_cmd) over the TLS transport (hub_tls_transport) and the NVS token store.
 * STUBBED (not wired): the BLE adapter (scan, bond, encrypted read), Wi-Fi join, OLED and touch, SNTP,
 * and the poll loop that would call hub_sync_poll_sensor_tok. */
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hub_claim_cmd.h"
#include "hub_nvs_tokens.h"
#include "hub_pair_cmd.h"
#include "hub_pairing.h"
#include "hub_port.h"
#include "hub_sensor_id.h"
#include "hub_tls_transport.h"

static const char *TAG = "hub";

/* Stub BLE pairing read: the ESP-IDF NimBLE adapter is not written (needs the dev board).
 * Returns a link error, so the "pair" command answers "err link_error" and stores nothing. */
static int stub_pair_read_id(void *ctx, char *id_out)
{
    (void)ctx;
    (void)id_out;
    return -1;
}

void app_main(void)
{
    static hub_pairing_t pairing;
    static char resp[1024];
    hub_port_t port;
    pairing_init(&pairing);
    memset(&port, 0, sizeof port);
    port.ble.pair_read_id = stub_pair_read_id;
    const bool nvs_ok = (hub_nvs_tokens_init() == ESP_OK);
    if (!nvs_ok) ESP_LOGE(TAG, "NVS init failed: no per-sensor tokens, claim refused");

    /* [assumption: the hub's hw_id is "nw-" + its Wi-Fi STA MAC, the same scheme as the sensors' ids.] */
    uint8_t mac[6] = {0};
    char hub_id[HUB_SENSOR_ID_BUF];
    (void)esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(hub_id, sizeof hub_id, "nw-%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    if (!report_sensor_id_ok(hub_id)) ESP_LOGE(TAG, "hub id is not a valid nw- id");

    const hub_claim_ctx_t claim = {
        .transport = &hub_tls_claim_transport,
        .store = &hub_nvs_token_store,
        .base_url = CONFIG_HUB_CLOUD_BASE_URL,
        .hub_hw_id = hub_id,
        .fw = "0.1.0-dev",
        .store_ready = nvs_ok,
    };

    ESP_LOGI(TAG, "hub start: %u sensors paired; console commands: pair, claim <token>", (unsigned)pairing_count(&pairing));

    char line[HUB_CLAIM_CMD_MAX_LINE + 4u];
    char reply[64];
    for (;;) {
        if (fgets(line, sizeof line, stdin) == NULL) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (strchr(line, '\n') == NULL && strlen(line) == sizeof line - 1u) {
            /* Over-long line: drop the rest up to the newline so a tail cannot act as a command. */
            int c;
            while ((c = fgetc(stdin)) != EOF && c != '\n') {}
            strcpy(line, "?");
        }
        if (hub_claim_cmd_is_claim(line)) {
            (void)hub_claim_cmd_handle(&claim, &pairing, line, resp, sizeof resp, reply, sizeof reply);
        } else {
            int ui_ev = -1;
            (void)hub_pair_cmd_handle(&port, &pairing, line, reply, sizeof reply, &ui_ev);
        }
        memset(line, 0, sizeof line);                    /* the line may hold a claim token */
        printf("%s\n", reply);
    }
}
