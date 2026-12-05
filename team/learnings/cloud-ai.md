# Playbook: Cloud AI (Sana)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: care-tips engine (4.B3), analytics (4.B4), MCP server (4.B5), model-training infra. Growth goal: hand-computed tests before live data.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro (last: Sprint 5 retro, 2026-12-04). Never relaxes TEAM.md §5 hard rules.

## Rules
1. **Never show LLM output to a user without deterministic, unit-tested guardrails.** Guardrails run after the model and can veto it.
   *Check:* the tips guardrail tests in `projects/plant-monitor/cloud/tips/test/` (run by `projects/plant-monitor/cloud/test.sh`, section 6) must feed one model output the guardrail must veto. Confirm that case exists; if not, add it.
   *Why:* the model suggests, the rules decide; a guardrail that is not tested is not a guardrail.
   *Source:* FR-P02; role file (tips).

2. **Say "merged" or "on main" only after `git merge-base --is-ancestor <sha> origin/main` succeeds.** A fix pushed into another PR's branch after that PR reached main is not on main.
   *Why:* #117 went into the #114 branch after #114 merged and shipped only through #123; #134 went into the #130 branch and needed the rescue in #137.
   *Source:* S3 reports 17 Nov (#117), 19 Nov (#137, #134).

3. **Write a live check that was skipped or blocked as "not run", with its blocker ID.** Never write it as "pass", and never count its row as Done.
   *Why:* the api-keys and daily-series live rows were blocked on A-177 (30 Nov and 1 Dec reports), and the 5.11 live TLS check was skipped on A-184; "not run" keeps the gap visible to Arsany.
   *Source:* S5 reports 30 Nov and 1 Dec (A-177), 2 Dec (4 rows Skipped), 3 Dec (5.11 Skipped, A-184).

4. **Name the environment every test ran on, in the PR's "what was run" section.** An offline test on a local database proves the file, not the live database. Write "live not checked" when that is the case.
   *Why:* PR 288 (5.12) ran on a local PostgreSQL only; its body states the live `nilwerk-cloud` database was not touched or queried.
   *Source:* PR 288 (merged 2 Dec).

5. **[proposed] For each rule a test asserts, break that rule in a scratch copy and show the test fails. One mutant per asserted rule.** A test with one mutant passes for the wrong reason on every rule that has none.
   *Why:* PR 288 asserted five checks and ran two negative controls (the `n` cap and the raw-delete); the batch-continues and second-run checks had no mutant.
   *Source:* PR 288 body (2 Dec) only. Not found in the S5 reports. Single source, so proposed.

6. **Before any fix round, check the PR's state and base.** If the PR is already merged or its base is not main, open the fix against main (or retarget it) and say so.
   *Why:* #127 merged before Poppy's fixes; #134 was stacked on #130 and missed main.
   *Source:* 18 Nov and 19 Nov reports (lesson lines).

7. **Estimate the runtime of any suite before you add it to a slice. A suite over ~2 min goes to a CI job, not to the slice.** Put the mutation suite (about 15–18 min) in a scheduled or path-gated CI job.
   *Why:* the 15-min mutation suite ran inside a ≤5-min slice and took 31.9 min for a 2.5 h task.
   *Source:* 4.B2c path guard, 18 Nov report; CI-M1 #138.

8. **Never run `test.sh` and `mutation.sh` together in one worktree.** Run them one after the other, or in separate worktrees.
   *Why:* the two runs clash on shared state and give false results.
   *Source:* 18 Nov lesson (Sana, Lead).

9. **Safety filters fail closed.** A negation or keyword check that misses a negation must block, not pass. *Check:* a fixture with a negated phrase must be blocked by the test.
   *Why:* keyword negation in the tips filter was fail-open (N-1); one miss is a bad-advice path to a user.
   *Source:* 4.B3 slice 1 QA, 17 Nov (Ines).

10. **Never use the classifier under test as its own oracle.** Expected results come from fixtures written by hand, or from an independent rule list.
    *Why:* a self-checking test passes whatever the classifier does.
    *Source:* 4.B3 QA, 17 Nov (Ines); PR 288 wrote its expected values by hand (2 Dec).

11. **Validate provider output and injected-provider output as strictly as model output.** Malformed forecast input, empty fields and out-of-range values are rejected before the guardrail runs.
    *Why:* the injected provider path skipped checks that the model path had (N-3).
    *Source:* 4.B3 QA, 17 Nov (Ines).

12. **Any guard on a stored format needs a contract note in the producing task and a DB CHECK constraint.** The migration that adds the CHECK needs Arsany's approval before it is applied (Needs Arsany).
    *Why:* a path guard that is only in code can be bypassed by any writer that skips the function.
    *Source:* #134 (Theo); 18 Nov report, A-108 (migration 20261117000008).

13. **Do not say "deployed" or "live" until the migration is applied and the function is deployed.** A merged PR is not a deployment.
    **No agent deploys without Arsany's explicit approval recorded in Needs Arsany (TEAM §9).**
    **Name the deploy route and its owner in the PR before you say a function is live.**
    **Order the Needs Arsany items: the guard PR is merged first, then the deploy.**
    *Why:* #130 was merged while its deploy waited on A-108; the merged daily-series and api-keys functions stayed undeployed for days while the route waited on a decision (A-146, A-152).
    *Source:* 19 Nov report, A-108 note; S4 reports 26 and 27 Nov (A-146, A-152).

14. **Mutate the real caller path and the UI layer, not only the unit under test.** A field that only the screen reads stays unguarded unless a UI-level test covers it.
    *Why:* the export gate was guarded in the service but not in the screen.
    *Source:* #117 (Ines), #139 (Ines), 19 Nov lessons.

15. **On a destructive path, fail open for cleanup and fail loud for reporting.** A "nothing to lose" exception that opens a gate needs a guard against systematic use.
    *Check:* none on main yet. Add a test that makes the cleanup step fail and asserts that delete still completes and that "removed" is reported only when removal happened.
    *Why:* a cleanup error must not block delete, but a report that says "removed" must be true; an all-null exception could be used to skip the export check (A-111).
    *Source:* #139 (Theo/Leo), #133 (Theo), 18 Nov and 19 Nov reports.

16. **When validating retained state, check every index and bound member of the struct, not only the first.**
    *Why:* the poison guard keyed on the last sequence number never fired; only the first member was checked.
    *Source:* #122 (Theo, QA FAIL), #140 (Theo/Mira).

17. **Make the test runner run every test file, and check the count in CI.** Compare the count with the local count, and fail CI if the count drops.
    *Why:* `cloud/test.sh` ran 31 of 68 tips tests in CI because of a glob mismatch.
    *Source:* #121, 17 Nov report (Kai).

18. **Every new `cloud/` folder is linted and type-checked in CI before its first merge.**
    *Why:* `cloud/tips` was not Deno-linted or typechecked until #120.
    *Source:* 17 Nov pipeline gaps (Kai).

19. **A new scheduled CI job names a watcher and gets an alert on failure before the team relies on it.**
    *Why:* the nightly mutation run (#138) had no named watcher; A-112 was raised for it.
    *Source:* #138, A-112 (19 Nov report).

20. **Error messages match the server's real step order and what reached the device.** Test the message against the failure you are describing, including partial failure.
    *Why:* "nothing removed" was false on partial failure; a copy that does not match the step order misleads the user.
    *Source:* #133 and #117 (Theo/Leo), 18 Nov and 17 Nov lessons.

21. **Quote test counts and mutant counts only from the CI run log, never from a PR body or memory.**
    *Why:* a PR body said 67+62 while the CI run showed 66+61.
    *Source:* Poppy, 19 Nov lessons; #138.

22. **Code against a provider interface with a mock provider until Q-13 is answered.** No real provider call is made in code or tests.
    *Why:* the provider decision is still open; a mock keeps CI deterministic and key-free.
    *Source:* Questions tab Q-13; role file.

23. **Never put real API keys in code, tests or logs.** CI uses mocks only.
    *Why:* secret leakage is a hard-rule risk (TEAM.md §5).
    *Source:* role file; TEAM.md §5.

24. **Version every prompt file and test prompts with fixtures that assert constraints on the output, not exact text.**
    *Check:* none on main yet (no prompt-fixture runner in `projects/plant-monitor/cloud/test.sh`). Add a runner that asserts constraints on the output, not exact text.
    *Why:* exact-text tests break on every wording change and miss real violations.
    *Source:* role file (tips prompts).

25. **Put an estimated cost per premium user per month in the PR for every LLM or API call path.**
    *Why:* cost feeds the 2.6 plan; a call path without a cost note cannot be priced.
    *Source:* role file (cost rule).

26. **The MCP server is read-only, and a test proves that a revoked key fails.**
    *Why:* a write tool or a revoked key that still works is a security break.
    *Source:* role file (MCP, FR-P03).

27. **Put the owner filter in SQL, and test it with two users, when a function uses the service-role key.** Service-role calls bypass RLS, so only an SQL-level filter is enforced.
    *Why:* a code-side filter alone is one mistake away from a cross-user leak on the service-role path.
    *Source:* S4 report 23 Nov (Sana, 4.B5); TEAM.md §6 (RLS on every table).

28. **Measure the agent minutes of every build and fix round, and log them with the human estimate.** Harness durations are the source, not the agent's own clock.
    *Why:* the own clock read short against wall time; the S3 ratio is only comparable when measured the same way.
    *Source:* 19 Nov report (time note).

29. **Public text carries no PR numbers, task IDs, decision IDs (A-0xx), file paths or first names (captions, showcase, alt text).** Grep the caption before the PR.
    *Why:* the 4.B2c caption carried a PR number, a review ID and migration wording (Needs Arsany content).
    *Source:* Theo on #144 (20 Nov).

30. **A mutation search string must follow the call shape after any API change.** Update the pattern in the same PR as the API change.
    *Why:* TS-2 broke when the ingest moved to the batch call, and the suite reported a missing pattern, not a real failure.
    *Source:* PR #303 CI.

31. **Fail closed on the forwarding header: refuse unless it is present and equals `https`.**
    *Why:* a missing header passed the plain-HTTP check.
    *Source:* PR #303 QA.

32. **Keep the body in line with the schema the receiver validates.** The schema is the contract, and an unknown field is refused.
    *Why:* the receiver refuses any field the schema does not list (ADR-019a).
    *Source:* ADR-019a, PR #306.

33. **Do not invent a field the schema lacks; add it in the ADR first.**
    *Why:* the per-sensor id needed a schema change, and that change had to be decided before the code used it.
    *Source:* PR #306.

34. **Mutate the migration that holds the live function body, and name it in the mutant.** When a later migration uses `create or replace`, a mutant on an earlier copy is overwritten and survives.
    *Why:* the ingest mutants (SQL-15, SQL-16) target migration 13 for this reason; mutation.sh already documents it for SQL-2 and the RLS policy.
    *Source:* PR for ADR-019a (Sana, 5 Dec 2026).

35. **Compare the live migration versions with the file names before a runbook says "apply".** The live project records its own version IDs when a migration is applied by hand.
    *Why:* 12 and 13 were live as 20261205225606 and 20261205225614, so `supabase db push` would not see the files as applied and would run them again.
    *Source:* DEPLOY-INGEST.md step 2 (owner-supplied IDs, Dec 2026).

36. **Write a smoke body from the schema the ADR accepted, not from an earlier PR's body.** A smoke test built from a superseded body proves the wrong contract.
    *Why:* step 5 still carried the hub V2 body after ADR-019a made the v1 device report the one body.
    *Source:* ADR-019a decision 1; DEPLOY-INGEST.md step 5.

## Adopted from the Drive skills (5 Dec 2026)
- Parametric models: every dimension named and in mm, checked for validity and bounding box before a render is trusted.
