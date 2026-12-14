# V2 host simulation (sensor + hub linked, mocked sensors, gated BLE link, flash clock). Not QEMU, not hardware.
# Run: make -C projects/plant-monitor/v2/sim test
V2 := ..
CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -g -O0
INC := -I$(V2)/hub/include -I$(V2)/sensor/src
HUB := $(V2)/hub/src/hub_pairing.c $(V2)/hub/src/hub_link.c $(V2)/hub/src/hub_sync.c \
       $(V2)/hub/src/hub_ingest.c $(V2)/hub/src/hub_reading_json.c
SENSOR := $(V2)/sensor/src/pairing.c $(V2)/sensor/src/uart_pair.c $(V2)/sensor/src/ble_adv.c \
          $(V2)/sensor/src/sample_buffer.c $(V2)/sensor/src/sensor_cycle.c $(V2)/sensor/src/sensor_store.c
BUILD := build

.PHONY: test clean

test: $(BUILD)/sim
	./$(BUILD)/sim

$(BUILD)/sim: sim.c $(HUB) $(SENSOR) | $(BUILD)
	$(CC) $(CFLAGS) $(INC) -o $@ sim.c $(HUB) $(SENSOR)

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
