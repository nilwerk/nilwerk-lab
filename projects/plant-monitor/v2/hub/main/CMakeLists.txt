# The hub logic (host-tested, ../test) is compiled as-is. No driver component yet: BLE, Wi-Fi, OLED and touch are stubs in main.c; the serial pair command is wired.
idf_component_register(
    SRCS "main.c"
         "hub_nvs_tokens.c"
         "../src/hub_claim.c"
         "../src/hub_link.c"
         "../src/hub_sync.c"
         "../src/hub_forecast.c"
         "../src/hub_ingest.c"
         "../src/hub_link.c"
         "../src/hub_pairing.c"
         "../src/hub_pair_cmd.c"
         "../src/hub_poll.c"
         "../src/hub_reading_json.c"
         "../src/hub_sync.c"
         "../src/hub_ui_fsm.c"
    INCLUDE_DIRS "." "../include"
    REQUIRES nvs_flash)
