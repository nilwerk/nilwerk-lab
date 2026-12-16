# The hub logic (host-tested, ../test) is compiled as-is. BLE, Wi-Fi, OLED and touch are still stubs in main.c;
# the serial pair and claim commands, the NVS token store and the TLS transport are wired.
# Components are required unconditionally (firmware rule 6): never make REQUIRES depend on CONFIG_*.
idf_component_register(
    SRCS "main.c"
         "hub_nvs_tokens.c"
         "hub_tls_transport.c"
         "../src/hub_claim.c"
         "../src/hub_claim_cmd.c"
         "../src/hub_forecast.c"
         "../src/hub_http_policy.c"
         "../src/hub_ingest.c"
         "../src/hub_link.c"
         "../src/hub_pairing.c"
         "../src/hub_pair_cmd.c"
         "../src/hub_poll.c"
         "../src/hub_reading_json.c"
         "../src/hub_sync.c"
         "../src/hub_ui_fsm.c"
         "../src/hub_ui_view.c"
    INCLUDE_DIRS "." "../include" "../../../firmware/components/upload/include"
    REQUIRES nvs_flash esp_http_client esp-tls mbedtls)
