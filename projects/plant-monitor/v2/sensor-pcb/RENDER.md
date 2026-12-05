# Sensor board render (top view)

`sensor_pcb_top.svg` is drawn from `plant_buddy.kicad_pcb` on main by `render_pcb.py` (pad parser) and `draw_sensor_pcb.py` (SVG). Run: `python3 render_pcb.py plant_buddy.kicad_pcb && python3 draw_sensor_pcb.py`.

Test pads: TP1 VBAT, TP2 GND, TP3 TIO (pin 9), TP4 TCK (pin 8), TP5 RST, TP6 USB_DP, TP7 USB_DM, TP8 BTN, TP9 UART_TX, TP10 UART_RX.

The antenna keep-out is drawn as a dashed box from the README, not read from the file. Positions are from the board file, not checked against a fabricated board.
