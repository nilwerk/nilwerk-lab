# Open decisions for the owner, 5 Dec 2026

Source: 5 Dec daily report, V2.md, ADR-019a, DEPLOY-INGEST.md, hub and app code (all merged state as of 5 Dec 2026, 23:30 UTC). "not in repo" means the A-number could not be confirmed from the repo; the Needs Arsany sheet is not in the repo.

| # | Decision | A-number | Options | Recommendation | Blocks |
|---|---|---|---|---|---|
| 1 | PCBA assembly side | A-201 per 5 Dec report (not in repo Needs tab) | Two-sided as designed; top-side only | Two-sided as designed, as the 5 Dec report records. Owner to confirm and close | Sensor PCBA order (#320 checklist) |
| 2 | Dry-soon threshold | not in repo | 24 h to dry (app, `DRY_SOON_HOURS`, PR #302); moisture below 30 % (hub README `hub_forecast`, PR #301). Both `[proposed]`, not calibrated | Pick one rule and use it in both places. Owner to decide; calibrate later | Forecast badge (FR-E01), hub forecast, demo acceptance |
| 3 | ADR-019a section 6 (schema and `ingest_batch` change for PR 7.7) | not in repo (approvals on the ADR are A-196, A-199) | (a) Close as done: #323 merged the schema field; check `ingest_batch` in #303. (b) Reopen and amend the ADR. The options file `ADR-019a-decision-options.md` is not in the repo | (a), after a check of `ingest_batch` against the ADR | Ingest deploy (#321 runbook); 7.7 close |
| 4 | Ingest backup ID | not in repo | Take a backup in Dashboard > Database > Backups, or `pg_dump` with own connection string | Take the backup before deploy; write its ID in the Agent Log (`cloud/DEPLOY-INGEST.md` step 1). No ID is recorded in the repo | Ingest deploy (owner runs #321) |
| 5 | SW1 height (enclosure v3 input) | not in repo | Read the exact-code datasheet (not in repo); or measure a received switch with calipers | Measure a received switch. Keep 1.5 mm (SECONDARY) until then | Enclosure v3 inner height (fit check rows 54 and 58) |
| 6 | Firmware re-verdict on #300 and #301 heads | not in repo | Re-run QA on the merged heads: #300 `db47566`, #301 `a63bdd8`. Both were FAIL then re-run; the last verdict is not in the repo | Ines to record a verdict on the merged heads in the repo | QA sign-off for 7.3 and 7.4 |
| 7 | Sensor token provisioning (ADR-019a O-1) | not in repo | Not written in ADR-019a; the ADR says only that it is open | Decide before the first end-to-end hub post | Hub posts (7.7, 7.4) |
