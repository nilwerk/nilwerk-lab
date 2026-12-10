/* V2 hub ESP-IDF scaffold (A-211): boots, logs, and links the host-tested hub logic.
 * Scope: no BLE, no Wi-Fi, no OLED in this slice. */
#include <stdio.h>
#include "esp_chip_info.h"
#include "esp_log.h"
#include "esp_system.h"

static const char *TAG = "hub";

void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    ESP_LOGI(TAG, "V2 hub scaffold boot: %s, %d core(s), rev %d", CONFIG_IDF_TARGET, chip.cores, chip.revision);
    ESP_LOGI(TAG, "scope: scaffold only (no BLE, Wi-Fi or OLED in this slice)");
}
