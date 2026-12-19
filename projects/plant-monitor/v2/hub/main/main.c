/* V2 hub app, ESP32-S3 (A-211). The pure-C hub logic from ../src is linked unchanged.
 * Wired here: the USB-Serial/JTAG console (A-220) with the "pair" command (hub_pair_cmd) and the
 * "claim <token>" command (hub_claim_cmd) over the TLS transport (hub_tls_transport) and the NVS token store.
 * The status view (hub_ui_view, driven by hub_ui_fsm) draws through an OLED port. The display driver is not
 * written, so the port mirrors each row to the console as "[oled] <row>: <text>".
 * STUBBED (not wired): the BLE adapter (scan, bond, encrypted read), Wi-Fi join, the OLED driver and touch,
 * SNTP. The poll step (V2 plan 7.4, A-242) runs in the loop: each paired sensor is polled once per 60 s slot,
 * and a failed poll waits for the next slot. Its BLE and clock ports are still stubs, so it polls nothing yet. */
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hub_claim_cmd.h"
#include "hub_http_policy.h"
#include "hub_nvs_tokens.h"
#include "hub_pair_cmd.h"
#include "hub_pairing.h"
#include "hub_poll.h"
#include "hub_port.h"
#include "hub_sensor_id.h"
#include "hub_sync.h"
#include "hub_tls_transport.h"
#include "hub_ui_view.h"

static const char *TAG = "hub";

/* Stub BLE pairing read: the ESP-IDF NimBLE adapter is not written (needs the dev board).
 * Returns a link error, so the "pair" command answers "err link_error" and stores nothing. */
static int stub_pair_read_id(void *ctx, char *id_out)
{
    (void)ctx;
    (void)id_out;
    return -1;
}

/* Console mirror of the OLED until the SSD1306 driver exists (needs the dev board). */
static int console_show_line(void *ctx, unsigned row, const char *text)
{
    (void)ctx;
    printf("[oled] %u: %s\n", row, text);
    return 0;
}

static void draw(const hub_oled_port_t *oled, ui_state_t st, const hub_view_model_t *m)
{
    if (hub_view_render(oled, st, m) != 0) ESP_LOGW(TAG, "view render failed");
}

/* Keeps the poll scheduler in step with the pairing store: a newly paired slot is enabled (first poll at once),
 * a freed slot is disabled. (V2 plan 7.4, A-242) */
static void poll_sync_slots(hub_poll_t *poll, const hub_pairing_t *pairing, uint32_t now)
{
    for (int i = 0; i < (int)HUB_MAX_SENSORS; i++) {
        const bool paired = pairing_get(pairing, i) != NULL;
        if (paired && !poll->enabled[i]) poll_enable(poll, i, now);
        else if (!paired) poll_disable(poll, i);
    }
}

/* One poll step of the loop (V2 plan 7.4, A-242, FR-D03, ADR-019 steps 4 and 5). Due slot = one sensor, polled once
 * per HUB_POLL_INTERVAL_MS (60 s). The slot is marked polled whatever the answer, so a failed poll (no sample, link
 * error, clock not synced, no response) is retried at the next 60 s slot, never at once. */
static void poll_tick(hub_poll_t *poll, hub_pairing_t *pairing, const hub_port_t *port, const char *ingest_url,
                      char *scratch, size_t scratch_cap, uint32_t now)
{
    poll_sync_slots(poll, pairing, now);
    const int slot = poll_next_due(poll, now);
    if (slot < 0) return;
    (void)hub_sync_poll_sensor_tok(port, &hub_nvs_token_store, ingest_url, hub_tls_ingest_transport,
                                   pairing, slot, "0.1.0-dev", scratch, scratch_cap);
    poll_mark_polled(poll, slot, now);
}

void app_main(void)
{
    static hub_pairing_t pairing;
    static char resp[1024];
    static hub_poll_t poll;
    static char poll_scratch[1024];
    hub_port_t port;
    pairing_init(&pairing);
    poll_init(&poll);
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

    /* The sync posts to <base>/ingest. An empty or non-https base leaves ingest_url empty, and nothing is posted. */
    char ingest_url[160] = "";
    if (hub_join_url(ingest_url, sizeof ingest_url, CONFIG_HUB_CLOUD_BASE_URL, "/ingest") < 0) {
        ingest_url[0] = '\0';
        ESP_LOGE(TAG, "cloud base URL is not https: no sensor polls");
    }

    const hub_oled_port_t oled = { console_show_line, NULL };
    hub_view_model_t view = { .pairing = &pairing };        /* wifi_up, clock_synced: stubs, so false */
    ui_state_t ui = UI_HOME;
    draw(&oled, ui, &view);

    ESP_LOGI(TAG, "hub start: %u sensors paired; console commands: pair, claim <token>", (unsigned)pairing_count(&pairing));

    char line[HUB_CLAIM_CMD_MAX_LINE + 4u];
    char reply[64];
    for (;;) {
        /* Poll step (V2 plan 7.4, A-242). The console read below blocks, so this runs between console lines only. */
        if (ingest_url[0] != '\0')
            poll_tick(&poll, &pairing, &port, ingest_url, poll_scratch, sizeof poll_scratch, pdTICKS_TO_MS(xTaskGetTickCount()));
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
            if (hub_claim_cmd_handle(&claim, &pairing, line, resp, sizeof resp, reply, sizeof reply) == CLAIM_OK)
                view.claimed = true;
        } else {
            int ui_ev = -1;
            /* The console stands in for the touch taps: Sensors, then Pair, before the blocking pairing read. */
            ui = ui_next(ui_next(UI_HOME, UI_EV_TAP_SENSORS), UI_EV_TAP_PAIR);
            draw(&oled, ui, &view);
            (void)hub_pair_cmd_handle(&port, &pairing, line, reply, sizeof reply, &ui_ev);
            ui = ui_ev >= 0 ? ui_next(ui, (ui_event_t)ui_ev) : UI_SENSOR_LIST;
        }
        draw(&oled, ui, &view);
        memset(line, 0, sizeof line);                    /* the line may hold a claim token */
        printf("%s\n", reply);
    }
}
