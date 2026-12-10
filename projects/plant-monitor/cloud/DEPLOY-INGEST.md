# Deploy runbook: hub ingest (task 7.7, PR #303)

Written by Sana (Cloud AI). **Every step is OWNER ONLY (Arsany).** Nothing here has been run by an agent.
Project: `nilwerk-cloud`. Never paste keys, tokens or DB strings into the repo, chat or logs.
Set once in your shell: `URL=https://<project-ref>.supabase.co` and `PUB=<publishable key>`.

## 1. Gateway check: x-forwarded-proto is a single `https` (OWNER ONLY)
Read-only. Sends no device token and an empty JSON body, so nothing is written.
```
curl -s -o /dev/null -w '%{http_code}\n' -X POST "$URL/functions/v1/ingest" \
  -H "apikey: $PUB" -H 'Content-Type: application/json' -d '{}'
```
- Expect `401`. The handler checks the proto header before the token, so 401 means the header is exactly `https` (after trim and lower-case) and the request reached the token check.
- `426` means the header is absent, is `http`, or has several values. **Stop. Do not deploy.** Ask the Lead.
- Any `500` or other code: stop and read the function logs.

## 2. Apply migrations `20261205000012_ingest_hub_v2.sql`, then `20261205000013_ingest_sensor_id.sql` (OWNER ONLY)
Both change only `public.ingest_batch` (`create or replace`, grants kept), in this order. No table changes. 13 needs 12 underneath it.
Live note: both are already applied to `nilwerk-cloud` under other version IDs (12 as `20261205225606`, 13 as `20261205225614`). The version IDs in the migration table therefore do not match the file-name prefixes, so `supabase db push` will not see the files as applied and would run them again (harmless: `create or replace`). Check the function (2.3), not the version table.
1. Take a backup first: Dashboard > Database > Backups, or `pg_dump` with your own connection string. Write the backup id in the Agent Log.
2. Apply from a checkout of `main` at or after the #303 merge, 12 then 13: `supabase db push --project-ref <ref>` (or paste each file into the SQL editor, in that order).
3. Check: `select prosrc like '%device_mismatch%' and prosrc like '%sensor_id%' from pg_proc where proname = 'ingest_batch';` expect `true`.

## 3. Deploy the `ingest` function from main (OWNER ONLY)
Run after step 2, from a checkout of `main`. Route: Supabase CLI. Approved by: Arsany.
```
supabase functions deploy ingest --project-ref <ref>
```
`verify_jwt` stays `false` (from `supabase/config.toml`). Re-run step 1 after the deploy.

## 4. Rollback (OWNER ONLY)
The migration has no data change, so rollback is a function redeploy plus, if needed, the old function body.
1. Function: check out `79097cf` (main before #303), then `supabase functions deploy ingest --project-ref <ref>`. That version has no proto check and no hub V2 path.
2. Database (only if step 2 was applied and must be reverted): in the SQL editor, run `create or replace function public.ingest_batch` from `supabase/migrations/20261108000004_device_api.sql` (its body starts at line 61 and ends at `$$;` on line 107). This removes the `device_mismatch` checks (device_id and sensor_id, so it also undoes 13) and restores the clearing of `fw_version`.
3. Record the rollback in the Agent Log. After a rollback, step 1 is not a valid check (the old code has no proto check).

## 5. Smoke test after deploy (OWNER ONLY)
Use a throwaway device made with the README "Live smoke test" steps 1 to 3 (`hw_id` `nw-` + 12 lower-case hex). Never a real hub or real token.
1. Step 1 check: `401`.
2. v1 device report, valid token: `POST $URL/functions/v1/ingest` with `Authorization: Bearer <device token>`, body
   `{"v":1,"sent_at":<unix now>,"trigger":"scheduled","fw":"0.3.1","sensor_id":"<test hw_id>","samples":[{"ts":<unix now>,"moisture_pct":40,"temp_c":21,"rh_pct":50,"lux":100,"vbat_mv":3800}]}`.
   Expect `200` with `accepted:1`. Send it again: expect `duplicates:1`, no new row.
3. Same token, `sensor_id` of another device (a second throwaway `nw-` id, not the token's): body as in 2 with a new `ts` (`<unix now> + 900`): expect `403` `device_mismatch`, no row written for that `ts`.
4. No token or a wrong token: expect `401`.
5. Check `readings` holds one row for the test device with `moisture_pct` 40 and a NULL for any missing value.
6. Delete the throwaway user (README step 5). Record pass or fail per step, no secrets.

## Agent Log
| When (Berlin) | Agent | Step | Result |
|---|---|---|---|
| 2026-12-10 23:04 CET | Kai (Pipeline / DevOps), A-205 | 1 gateway check on `nilwerk-cloud` (`lrlyzbzrvkehjvjcxgpc`), read-only | `401` (proto check passed; function already live at v5) |
| 2026-12-10 23:05 CET | Kai | 2 migrations | Not run (task rule: no new migration today; 12 and 13 already live per the note above) |
| 2026-12-10 23:05 CET | Kai | 3 deploy `ingest` from `main` (`7b783b3`) | BLOCKED: no scoped CLI deploy access in this environment (`supabase` CLI not installed, no `SUPABASE_ACCESS_TOKEN`). Not deployed. Needs Arsany to provide access or run step 3. |
| 2026-12-10 23:05 CET | Kai | 5 smoke test | BLOCKED: throwaway device token (A-219) not in the secret store. Not run. |
| 2026-12-10 23:05 CET | Kai | Backup id (step 2.1) | Not taken (no migration applied) |
