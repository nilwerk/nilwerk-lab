# F-08: live TLS chain check of the ingest host against the GTS Root R4 pin

- Date: 2026-12-02 (Europe/Berlin)
- Task: 5.11, read-only check. Owner decision A-181 (2): the live ingest host must chain to GTS Root R4, the pin in `projects/plant-monitor/firmware/components/upload/include/nw_ingest_ca.h`.
- Author: Kai (Pipeline / DevOps)

## Verdict: NOT RUN

The live check could not be run. The ingest host is not in the repository, so there is no host to connect to. No `openssl s_client` call was made, and no request of any kind went to any host.

## Why the host is unknown

- `nw_upload.h` takes the base URL as an argument. The firmware reads it from `CONFIG_PLANT_API_BASE_URL` (`nw_upload_idf.c`, line 223).
- The committed value is the placeholder `https://api.invalid`. The real URL is a build setting that is not committed (A-082, `projects/plant-monitor/v1/FIRMWARE-BENCH.md` section on `PLANT_API_BASE_URL`). Arsany gives it later.
- `firmware/sdkconfig.defaults.bench-ci` and the firmware README say the same. No `sdkconfig.defaults.local` exists in the checkout, and no `PLANT_API*` or `INGEST*` variable is set in the sandbox environment.
- `.github/workflows/release.yml` and `app-apk.yml` read the URL from the repository variable `SUPABASE_URL`. Reading repository variables is refused by this proxy (HTTP 403, "Access to this GitHub Actions path is not permitted through this proxy"), so the value could not be read.
- The sandbox was not used to guess a host.

## What was checked locally (no network)

This is not the live check. It only confirms that the pinned PEM is the certificate its header says it is.

- Command: `sed` extraction of the PEM from `nw_ingest_ca.h`, then `openssl x509 -noout -subject -issuer -dates -fingerprint -sha256`.
- Output summary:
  - subject = issuer = `C = US, O = Google Trust Services LLC, CN = GTS Root R4` (self-signed root)
  - notBefore Jun 22 2016, notAfter Jun 22 2036
  - SHA-256 fingerprint `34:9D:FA:40:58:C5:E2:63:12:3B:39:8A:E7:95:57:3C:4E:13:13:C8:3F:E6:8F:93:55:6C:D5:E8:03:1B:3C:7D`
- Result: the fingerprint matches the value written in the header comment.

## Command for the live run (to run once the host is given)

```
openssl s_client -connect <host>:443 -servername <host> -showcerts </dev/null
```

Then compare the issuer of the last certificate in the chain with GTS Root R4 (SHA-256 above). `</dev/null` means no data is sent. Only the TLS handshake happens.

## To close F-08

1. Arsany gives the real ingest base URL (A-082), or confirms the repository variable `SUPABASE_URL`.
2. Kai runs the command above from the sandbox, records the output summary here, and sets the verdict. PASS needs the chain to end in GTS Root R4 with that fingerprint. Anything else is FAIL.
3. If the sandbox cannot reach the host, the verdict stays NOT RUN with the reason written here.
