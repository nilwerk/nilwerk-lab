# Plant Monitor {{TAG}}: use the release files

v1 is a **function demo**: one perfboard unit (ESP32-C3 SuperMini, soil, air, light, battery), a printed box, the phone app, the cloud. Indoor use only. Not a product, not splash-proof, not certified.

## What is in this release

| File | What it is | Use it in step |
|---|---|---|
| `plant-monitor-{{TAG}}.apk` | Android app | 5 |
| `plant-monitor-{{TAG}}-firmware.zip` | ESP32-C3 flash files and the pairing-code tool | 3, 4 |
| `plant-monitor-{{TAG}}-case.zip` | Box: base and lid as 3MF (print), STL, STEP | 2 |
| `plant-monitor-{{TAG}}-wiring.zip` | Perfboard wiring diagram, layout, wiring guide | 1 |
| `plant-monitor-{{TAG}}-images.zip` | Images: app designs, box renders, wiring, unit photos, v2 PCB preview | reference |
| `SHA256SUMS` | Checksums of all files | check downloads |

You need: the parts list from the wiring guide, a soldering iron and multimeter, a 3D printer (PETG), a USB **data** cable, a computer with Python 3 and `esptool` (`pip install esptool`) and ESP-IDF v5.4 (only for step 4), an Android phone, and an account in the app.

## 1. Build the unit
1. Unzip the wiring zip. Read **WIRING.md** sections 1, 2 and 3 first (power rules, pin map).
2. Solder following `perfboard-layout.svg` and the pin map. Cell unplugged while you solder.
3. Before the first plug-in: check cell polarity with the multimeter and fix the TP4056 charge-current resistor (WIRING.md 2.5, 2.6).
4. **Keep J1 open whenever USB is connected.** Close J1 only to run from the cell.

## 2. Print the box
1. Unzip the case zip. Print `enclosure_v1_demo_base.3mf` and `enclosure_v1_demo_lid.3mf` (orientation is set).
2. PETG, 0.4 mm nozzle, 0.16 to 0.20 mm layers, 4 to 5 walls, 20 to 35 % infill.
3. Fit-check with the perfboard before closing. Never close the box while the cell charges.

## 3. Flash the firmware
J1 open, USB data cable into the SuperMini. Unzip the firmware zip, open a terminal in it, replace `PORT` (for example `COM5` or `/dev/ttyACM0`):
```
esptool.py --chip esp32c3 -p PORT -b 460800 write_flash --flash_mode dio --flash_size 4MB --flash_freq 80m 0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 plant_monitor.bin
```
Done when it prints `Hash of data verified` three times.
Note: this is the **same image as the bench test**. It stays awake on USB and uploads a reading once a minute. It is not the low-power production image.

## 4. Give the unit its pairing code (once per unit)
Without this the unit stays silent on Bluetooth. The code is secret: keep the output folder **outside** any git folder.
1. Read the unit id: `esptool.py -p PORT read_mac`. The id is `nw-` plus the 12 hex digits of the MAC, lower case, no colons (example `nw-aabbccddeeff`).
2. Make the secrets: `python3 tools/nw_sec2_gen.py gen --hw-id nw-aabbccddeeff --out ~/nilwerk-secrets`
   It writes `<id>.nvs.csv` and `<id>.label.txt` (the text `NW1:<id>:<code>`).
3. Build the NVS image (ESP-IDF terminal): `python3 $IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py generate ~/nilwerk-secrets/<id>.nvs.csv ~/nilwerk-secrets/<id>.nvs.bin 0x6000`
4. Write it: `esptool.py -p PORT write_flash 0x9000 ~/nilwerk-secrets/<id>.nvs.bin`
   Then flash step 3 again (it does not touch the NVS area). Delete the `.nvs.bin` afterwards. Use fresh units: this erases anything else stored.
5. Print `<id>.label.txt` as text and QR and stick it on the unit. Do not share the label.

## 5. Install the app and pair the unit
1. Copy the APK to the phone, allow "install unknown apps" for your file manager or browser, open the APK, install. (It is signed with a debug key: sideload only.)
2. Open the app and create an account (or sign in).
3. Power the unit from USB. Setup mode is open for 5 minutes after power-up. To open it again, hold the button on the SuperMini (BOOT) for 3 seconds.
4. In the app: **Add sensor**, scan the label QR (or type the code), follow the screens, name the plant.

## 6. Check that it works
1. Put the soil probe in the pot, the unit where the light sensor sees the room.
2. In the app open the plant: you should see soil, temperature, humidity, light. The hourly table fills hour by hour; hours without data are not shown.
3. Battery shows once the unit runs from the cell (J1 closed, USB unplugged).

## Known limits in v1
- Soil percentage uses a first dry/wet calibration, not a per-soil one.
- AI tips are rule-based. The MCP connection for an AI assistant is shown but not active. On-device AI is later.
- The device token is stored in plain flash (accepted for the demo). Findings F-01 and F-03 are accepted for v1 and fixed in v2.
- The PCB is v2. Its preview image is only a reference; do not order it.
