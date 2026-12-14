# V2 plant sensor: host-side build and unit tests (no SDK needed).
CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -pedantic -g -O0
SRC := src/readings_pack.c src/pairing.c src/ble_adv.c src/uart_pair.c src/sensor_cycle.c src/sample_buffer.c src/sensor_store.c
BUILD := build

.PHONY: test test-asan clean

test: $(BUILD)/test_sensor
	./$(BUILD)/test_sensor

test-asan: $(BUILD)/test_sensor_asan
	./$(BUILD)/test_sensor_asan

$(BUILD)/test_sensor: test/test_sensor.c $(SRC) | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -o $@ test/test_sensor.c $(SRC)

$(BUILD)/test_sensor_asan: test/test_sensor.c $(SRC) | $(BUILD)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -o $@ test/test_sensor.c $(SRC)

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)
