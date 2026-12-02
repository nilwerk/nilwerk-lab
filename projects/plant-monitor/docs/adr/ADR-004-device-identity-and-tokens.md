# ADR-004: Per-device bearer token, stored hashed

Status: Accepted for G2 review · Date: 2026-11-03 · Deciders: Theo

## Context
NFR-06 requires per-device credentials over TLS; FR-A08 requires release/re-claim; secrets must not be in the repo.

## Decision
Each device gets a random 256-bit token at claim time, stored in NVS on the device and as a SHA-256 hash in the DB. `/ingest` accepts `Authorization: Bearer`. Compromise or release revokes by deleting the hash. TLS with pinned CA bundle on the device. No shared fleet key, no secrets in firmware images.

### Addendum 2026-11-28: upload TLS must use the pinned CA bundle (NFR-06, owner row A-155)
Required behaviour: the device trusts only the pinned CA bundle defined for this ADR, not the full ESP-IDF certificate bundle. The current firmware does not do this (finding F-01): `projects/plant-monitor/firmware/components/upload/src/nw_upload_idf.c:142` sets `.crt_bundle_attach = esp_crt_bundle_attach`, which trusts the full bundle. This ADR records the requirement only; no code is changed here. Mira fixes the code in a separate PR. No owner decision accepts this gap: the A-155 accepted risk below covers token storage in flash, not the TLS trust store.

### Addendum 2026-12-02: F-01 TLS pin status (NFR-06, owner decision A-181 (1))
The 28 Nov addendum above is kept as history. Its statement "no owner decision accepts this gap" is now out of date. Status by path:
- **Upload (`POST /ingest`) and claim (`POST /device-claim`): pinned, closed in code.** Commit `a071978` (on main) sets `components/upload/include/nw_ingest_ca.h` to one public root, GTS Root R4 (SHA-256 `34:9D:FA:40:…:1B:3C:7D`). `nw_upload_idf.c` (`.cert_pem = NW_INGEST_CA_PEM`) and `components/provisioning/src/nw_prov_idf.c` trust only that PEM. An empty pin refuses the send, with no fallback to the certificate bundle. Checked offline by `firmware/test/host/check_upload_tls_pin.py`. Not yet compiled in ESP-IDF and not checked against the live ingest chain (security checklist F-08, open for Arsany).
- **OTA download: open.** `components/ota` has no TLS adapter yet (`nw_ota.h`: the `esp_https_ota` download is not written). `firmware/sdkconfig.defaults` still sets `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y`. Any OTA adapter must use this pinned CA, not the full bundle. Fix in v2 (security checklist, v2 backlog, F-01).

**Owner decision A-181 (1), Arsany, 2 Dec 2026:** F-01 is closed in code for the upload and claim path. A-179 (1 Dec 2026) keeps its acceptance for the OTA path only.

Pin rules that follow: the pinned CA is the only trust anchor for every new TLS client in the firmware. A change of pin certificate is an owner decision and needs a firmware update and an ADR addendum (rotation procedure is in the v2 backlog).

## Alternatives
- Per-device X.509 client certificates: stronger but needs a CA and provisioning line; excessive for 3 units (revisit for a client project).
- Shared API key: violates NFR-06.

## Consequences
+ Simple and revocable. - Token readable from flash of a physical unit (no flash encryption planned; see open question Q-H6 in `docs/architecture.md` section 10.4).
- **Owner decision A-155 (2026-11-28, Arsany, NFR-06):** the device token stored in flash without flash encryption is an **accepted risk for the v1 demo**, because all three units are owned by Arsany. **Flash encryption becomes a required task before the first customer unit** (open point Q-H6 in `docs/architecture.md` section 10.4). No customer unit ships without it.
