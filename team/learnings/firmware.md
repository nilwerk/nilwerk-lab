# Playbook: Firmware + Edge AI (retro S3 proposal, 2026-11-20; updated Sprint 5 retro, 2026-12-04)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: firmware (4.F*), edge AI (2.7, 4.AI*). Growth goal: host tests and simulator before any bench step; bench work goes to a work order.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
1. **List host tests, ESP-IDF build and hardware separately in every PR status line and result.** Host tests give the command and count, the build gives the CI run ID and job step, and hardware says "not run". *Why:* the S3 reviews had to correct "compiled" claims that only the host side supported. *Source:* TEAM §5 ("never invent results"); PR #122 and #128 QA; PR #140 review.

2. **Never write "compiled", "tested" or "works" for a target that did not run.** *Why:* the same unsupported claims as rule 1 would reach Arsany as verified. *Source:* TEAM §5; PR #140 review.

3. **Before you write "not run" or "not compiled", search the CI jobs on the head and the tag.** *Why:* on 3 Dec a "not compiled" claim was contradicted by a green firmware build. *Source:* report 2026-12-03 (Ines, PR #290).

4. **Name the head SHA you tested and check it before you report.** Run `git rev-parse HEAD` in a fresh worktree. Say "PASS at <sha>" and call the build green only when the CI job step for that same SHA is green. *Why:* the branch moved during QA on #128 (91ecf85, then f79c9fc, then 86c9ed9); the QA verdict was FAIL on the assigned head and the upload step was still running when QA last looked. *Source:* PR #128 QA comment (CI run 392 vs 397).

5. **State the power path (USB, supply or battery, and jumper position) for every powered bench step.** *Why:* a power loss clears RTC memory, and a USB-to-supply switch mid-test made the boot-loop guard test measure a fresh boot. *Source:* PR #279 review (Theo C2 and N1, 30 Nov).

6. **Never make an ESP-IDF component requirement conditional on `CONFIG_*`.** Put the component in `REQUIRES` (or `list(APPEND ...)`) unconditionally and gate the code with `#if CONFIG_...`. Build the config that enables the code before you claim it compiles. *Why:* CONFIG values are not set yet when requirements expand, so the conditional entry was silently dropped and the upload build failed in CI. *Source:* PR #128, CI run 392 (step 5 failed); 19 Nov report lesson.

7. **Turn every reviewer condition into a named host test that cites the review comment.** Put the review ID in the test name (for example `poison_guard_fires_theo_C1`). *Why:* conditions that live only in a comment get lost at merge. *Source:* Sprint 1 PR reviews; PR #122 (Theo C1).

8. **Prove each guard fires.** Feed the exact corrupted input to the guard and add a mutant that removes it; the test must fail on the mutant. Run it on the same head as the PR. *Why:* the poison guard in #122 was keyed on `last_seq` and never fired; only QA's adversarial run caught it (QA FAIL at 25dd6be). *Source:* PR #122 (Theo C1; QA FAIL then PASS at b27b1a4 with 49/49 mutants killed).

9. **Validate every field of persisted state after deep sleep (RTC and NVS), including indices used as array subscripts and timestamps.** Check each in the consistency function, with a test and a mutant per field. *Why:* a copy with a valid magic but an unchecked `att_head` could write past `attempts[]`, the same bug class the PR closed for the ring. *Source:* PR #140 review F1 (`state_consistent()` in `nw_cycle.c`).

10. **When a requirement cannot be met literally (size, latency, licence, data), raise a question to the Lead (TEAM.md §9) instead of silently substituting.** *Why:* silent workarounds hide a spec gap from Arsany. *Source:* Sprint 1 retro (Mira).

11. **Send any device-secret storage choice that is weaker than the agreed security level to Needs Arsany before the bench run.** Name the storage class (for example plaintext NVS) and who holds the master list. *Why:* the demo units store per-unit credentials in plaintext NVS; accepting that risk is Arsany's decision, not the agent's. *Source:* PR #132 (4.F2b); A-110 (19 Nov report).

12. **Put every bench-only item in `tests/procedures/` with a work order for Peter.** *Why:* agents cannot flash or measure. *Source:* role file; TEAM §5 and §12.

13. **List each bench-only item as UNVERIFIED in the PR.** *Why:* an unlisted bench item looks verified. *Source:* PR #112, #116, #122 ("ESP-IDF build and hardware not run").

14. **Give the bench results table one row per step, with no duplicate rows.** *Why:* a duplicate row hides a gap. *Source:* PR #279 review (Theo C5, N2).

15. **Fill every bench result cell with NOT RUN or BLOCKED, never blank.** *Why:* a blank cell reads as a pass on a bench sheet. *Source:* PR #279 review (Theo C5).

16. **Make the bench results table match the status line.** *Why:* on #279 the table said NOT RUN for row 18 while the status line said BLOCKED, so QA got two answers. *Source:* QA check 5, 2 Dec (PR #279).

17. **Carry the PR over, not a blind fix round, when the decision it depends on is still open.** Say so in the status line. *Why:* a round written against an unknown answer redoes the finding and does not close it (the PR #279 power-path fix waited on A-178). *Source:* report 2026-12-01 lessons (PR #279 review, A-178); report 2026-11-30 (fix round held for A-178).

18. **Trace what a default build does on a never-provisioned unit, and write the result into the bench procedure.** *Why:* the default build slept silently with the setup flow on, so the first bench user would have seen no data. *Source:* 17 Nov evening lesson; Peter's issue #68.

19. **Before you write "merged", check the commit is on main: `git merge-base --is-ancestor <sha> origin/main`.** A fix merged into another PR's branch after that PR reached main never lands on main. *Why:* #117's code reached main only through #123, and a path guard in #134 missed main. *Source:* 19 Nov report lessons (Lead and Sana; cross-role, same rule in their playbooks).

20. **Mark any dataset or licence you could not reach or read as "unverified" in the data card.** Never write a licence from memory. *Why:* an unreachable licence is an open legal risk, not a fact. *Source:* Sprint 1 retro, data card review.

21. **Put provenance (source dataset, licence, version, synthetic flag) in the data schema from the first slice.** *Why:* adding it later means relabelling every row. *Source:* Sprint 1 retro.

22. **Mark synthetic or augmented data as such, make it differ statistically from the training data (seeds, noise, sensor offsets), and report it separately.** *Why:* otherwise the metrics measure memorisation; only real metrics may be reported. *Source:* Sprint 1 `ml/` review.

23. **Window time series segment-aware: never build a window across a gap, reset or watering event.** *Why:* cross-segment windows leak and create fake features. *Source:* Sprint 1 `ml/` review.

24. **Write the integer (fixed-point) feature spec before training, and list all persistent device state (RTC/NVS: EMA, debounce counters, last values, upload state).** *Why:* float/int mismatches and forgotten state surface only at export or after deep sleep. *Source:* Sprint 1 retro; PR #140 (upload state found in review).

25. **Check N-of-M debounce against alert latency.** With 15-min samples, N-of-M delays an alert by (N-1) x 15 min plus the hourly report; state the worst case in the PR. *Why:* debounce can silently break the alert-latency requirement. *Source:* Sprint 1 retro.

26. **Keep contract constants (payload fields, thresholds, limits) in code, with the FR/NFR/A-ID in a comment.** *Why:* the ID lets reviewers trace a value and change it in one place. *Source:* Sprint 1 PR reviews.

27. **Add a golden-file drift test for the report payload.** Serialise it and compare to `docs/interfaces/device-report.schema.json` and a checked-in example. *Why:* the payload must match the schema exactly; drift is otherwise silent. *Source:* Sprint 1 PR reviews.

28. **Cite an NFR only for the limit it defines.** A budget you derive (for example an RTC byte cap) is tagged `[proposed]` and goes to the Lead as a question. *Why:* NFR-12 defines the sleep current, not a byte budget; a wrong citation misleads reviewers. *Source:* PR #140 review F3.

29. **Quote flash and RAM numbers only from `idf.py size` on the same head.** Mark any number not measured that way as "unverified". *Why:* PR #140 said `idf.py size` was not run, and the budget in the PR text came from host-side reasoning. *Source:* PR #140 review; TEAM §6 (< 30 KB flash, < 20 KB RAM).

30. **Copy test counts into docs from the runner output of the same head, never by hand.** *Why:* DEV_GUIDE said "19 of 19" while ctest ran 21. *Source:* PR #128 QA note 3.

31. **Warm the sensor up per its datasheet, power it only during a measurement, and smooth several spaced samples (EMA).** *Why:* readings are noisy right after power-on. *Source:* learning log 06 (project-specific timings in PROJECT LESSONS).

32. **Use deep sleep, not delay loops, between samples.** *Why:* `delay()` keeps the MCU at full power. *Source:* learning log 01.

33. **Before treating a flash or debug error as a code bug, check port, cable, board profile and boot/download mode.** *Why:* earlier flash and debugger errors were tool and board selection, not code. *Source:* learning logs 06, 08; checklist E6.

34. **Verify library API names against the library source before using them.** *Why:* a guessed method name (enableCharging vs enableCharge) cost a fix round. *Source:* learning log 08.

35. **Run `which -a python3` before `ml/` scripts and call the venv interpreter explicitly.** *Why:* several python3 binaries exist and the wrong one lacks packages or has the wrong version. *Source:* Sprint 1 retro.

36. **Work only in your own git worktree, never in the shared checkout. Reviewers and QA use a fresh detached worktree at the PR head.** *Why:* parallel agents otherwise overwrite each other, and stale build dirs hide failures. *Source:* Sprint 1 retro; PR #128 and #140 reviews.

37. **Slice work to one PR concern and under ~5 agent minutes per run.** If the host suite or a CI wait pushes a run past that, make the wait its own step. *Why:* the slowest Sprint 1 run took 10.6 min, and S3 build and fix rounds took 4–8 min each, which loses context. *Source:* Agent Log 11-05; S3 time tables (19 Nov report).

38. **Write bench and dev docs for the newest joiner (Peter, no ESP-IDF experience), then re-read them as that person.** Each missing step is a finding. Check: in a fresh worktree at the PR head, run each command the doc gives and record every step that fails or is missing. *Why:* the dev guide had to be checked by a reviewer reading it as a graduate who had never used ESP-IDF. *Source:* PR #124 (WO-005) QA PASS WITH NOTES on two heads.

39. **Keep public text free of PR numbers, task IDs, decision IDs, file paths and first names (captions, posts, alt text, showcase), as in the PR & Social playbook rule 4.** Grep the caption before the PR. *Why:* a showcase caption carried a task ID, a first name and a PR reference. *Source:* PR #140 review F2; 19 Nov lessons (Theo).

40. **Change app or firmware only after the bench artifact for the failing step is linked in the PR.** The artifact is the screen dump, serial line, HTTP response body or journal line for that step. *Why:* the Appium and BLE causes were wrong until the Pi journal and the step log arrived. *Source:* S4 reports 24 and 27 Nov (A-134).

41. **Check every advertised BLE name and UUID against the contract before a bench run.** A mismatch shows up as "no sensor found", not as a clear error. *Why:* the first S4 "no sensor found" was a wrong advertised service UUID. *Source:* S4 report 25 Nov (root cause 1, #212).

42. **Check an approved field against the schema's `additionalProperties` before coding it.** *Why:* the per-sensor id was approved but the schema rejects unknown fields. *Source:* PR #301.

43. **Check the QA suggested fix against the requirement before coding it.** *Why:* QA suggested flagging; the requirement and ADR-013 said store-with-flag, and the first fix dropped the reading. *Source:* PR #300, FR-D01.

44. **Derived outputs are not dropped readings: flag them, do not change them.** *Why:* the hub forecast for an out-of-range moisture is a derived result. *Source:* PR #301 decision.

45. **Mutate every guard and record the killed count from the same head's runner output.** *Why:* one guard survived in the first pass. *Source:* PR #300, PR #301.

46. **After a CHANGES REQUESTED, a fix push needs a new verdict on the new head before merge.** A verdict on the old SHA does not cover the fix. *Why:* the fix commit is the code that ships, so only a verdict on that SHA proves it. *Source:* 5 Dec 2026 V2 hub task (lead direction).

47. **A merged head with an unverified verdict is a process gap: report it, do not merge over it.** Check the verdict on the exact head SHA (`git rev-parse HEAD`) before the merge call. *Why:* a merge on an unverified head means the reviewed code and the shipped code can differ. *Source:* 5 Dec 2026 V2 hub task (lead direction).

48. **Find the component a task names with `grep` before editing it.** Confirm the function or regex is in the folder the task gives. *Why:* the V2 "hub device_id check" task named `v2/hub/`, but the only `device_id_ok` is in `v2/sensor/src/readings_pack.c`; a fix in the named folder would have changed nothing. *Source:* 5 Dec 2026 V2 hub task.

## Adopted from the Drive skills (5 Dec 2026)
- Confirm the exact board revision and pinout from vendor docs before wiring. Look-alike boards differ.
- Publish null or a status flag for missing data, never a fabricated zero.
- Keep credentials, SSID, broker address and tokens out of the repo and out of logs (TEAM §5).
- Flash or drive physical boards only through a work order for Peter (TEAM §12), after the serial port is confirmed.
- Report simulator results separately from physical tests.
