# Capacitor sourcing for the sensor PCBA order (A-229)

Checked 15 Dec 2026, about 06:36 UTC (07:36 Berlin). Nothing ordered. The BOM is not changed by this file.

**Order BOM:** `projects/plant-monitor/v2/sensor-pcb/bom_jlcpcb.csv`, last changed in `b55798e` (14 Dec 2026, 17:59 UTC, "[7.5] Sensor BOM: in-stock 0402 replacements"). It already lists the candidates below as the placed parts. Approving them confirms the current BOM. It does not change the BOM.

| ref | original part | candidate | package | value and voltage | stock and date | source | status |
|---|---|---|---|---|---|---|---|
| C2, C4 | Samsung CL05A225MQ5NSNC (LCSC C12530 in 5 Dec snapshot) | Yageo CC0402MRX5R5BB225, LCSC C106860 | 0402 | 2.2 µF, 6.3 V, X5R | DigiKey 255 (cut tape 311-1442-1-ND, 15 Dec 06:36 UTC). Mouser.kr 70,730, element14 KR 19,400, TME 5,824 (HARDLY_AVAILABLE). LCSC: no stock figure on page, **unverified** | DigiKey https://www.digikey.com/en/products/detail/yageo/CC0402MRX5R5BB225/2833607 · LCSC https://www.lcsc.com/product-detail/C106860.html | DigiKey lifecycle Active. Reel at DigiKey 0 stock with 10,000 MOQ. LCSC stock **unverified** |
| C3, C5, C9 | Samsung CL05B104KO5NNNC (LCSC C1525 in 5 Dec snapshot) | Murata GRM155R71C104KA88D, LCSC C71629 | 0402 | 100 nF, 16 V, X7R | DigiKey 11,901,443 (SKU), Mouser.kr 40,000, element14 KR 1,069,525. TME 0 (cannot be ordered). LCSC: no stock figure on page, **unverified** | DigiKey https://www.digikey.com/en/products/detail/murata-electronics/GRM155R71C104KA88D/675947 · LCSC https://www.lcsc.com/product-detail/C71629.html | DigiKey lifecycle Active. LCSC stock **unverified** |

## Originals, for the decision

- CL05A225MQ5NSNC: DigiKey 0 (TR, lead time 61 weeks), Mouser.kr 0, element14 no match, TME identity not verified. Zero stock confirmed at the two distributors checked.
- CL05B104KO5NNNC: DigiKey 0, Mouser.kr 0 (13,206,893 on order, not stock), **element14 KR 490,326 STOCKED** (cut tape, MOQ 10). This conflicts with the premise of A-229 for C3/C5/C9 if element14 is an acceptable source. Not resolved here.
- `stock_snapshot.csv` (5 Dec) shows LCSC stock of 870,300 for the C2/C4 original and 277,200 for the C3/C5/C9 original. These are old and unverified now. The file was not changed.

## Recommendation

approve the replacement for C2/C4 (candidate CC0402MRX5R5BB225, LCSC C106860) and C3/C5/C9 (candidate GRM155R71C104KA88D, LCSC C71629), after a live LCSC stock check of both LCSC numbers. Buy-now is not confirmed: LCSC stock is unverified for both candidates.

## Relation to PR #357

PR #357 (`agent/pcb/sensor-jlcpcb-package`) marks the LCSC stock of C2/C4 and C3/C5/C9 as not read. This table adds distributor stock for the same four parts (DigiKey, Mouser.kr, element14 KR, TME) and the lifecycle label. It does not give the LCSC stock, which is still open.
