/* V2 hub app, ESP32-S3 (A-211). The pure-C hub logic from ../src is linked unchanged.
 * Wired here: the serial "pair" console command (A-220, console is USB-Serial/JTAG) on top of hub_pair_cmd.
 * STUBBED (not wired): the BLE adapter (scan, bond, encrypted read), Wi-Fi, OLED and touch, SNTP. */
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hub_nvs_tokens.h"
#include "hub_pair_cmd.h"
#include "hub_pairing.h"
#include "hub_port.h"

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
    hub_port_t port;
    pairing_init(&pairing);
    if (hub_nvs_tokens_init() != ESP_OK) ESP_LOGE(TAG, "NVS init failed: no per-sensor tokens");
    memset(&port, 0, sizeof port);
    port.ble.pair_read_id = stub_pair_read_id;

    ESP_LOGI(TAG, "hub start: %u sensors paired; console command: pair", (unsigned)pairing_count(&pairing));

    char line[HUB_PAIR_CMD_MAX_LINE + 4u];
    char reply[48];
    for (;;) {
        if (fgets(line, sizeof line, stdin) == NULL) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (strchr(line, '\n') == NULL) {
            /* Over-long line: drop the rest up to the newline so a tail cannot act as a command. */
            int c;
            while ((c = fgetc(stdin)) != EOF && c != '\n') {}
            strcpy(line, "?");
        }
        int ui_ev = -1;
        (void)hub_pair_cmd_handle(&port, &pairing, line, reply, sizeof reply, &ui_ev);
        printf("%s\n", reply);
    }
}
