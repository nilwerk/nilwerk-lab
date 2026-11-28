# Sprint 4 retrospective (23 to 30 Nov 2026)

_Lead (Nora), run Sat 28 Nov 2026. Data: daily reports 23 to 27 Nov, the Plan and Agent Log as summarised there, and PR history. The sprint closes Mon 30 Nov; open items below are re-checked in Monday planning._

## 1. Goal and outcome

- **Sprint goal:** v1 perfboard function demo on 3 units (premium dashboard, tips, MCP connect, test plan, handover).
- **Goal: not met.** On the bench, sign-in and add-sensor pass, but the first reading never reaches "My plants" within 900 s (run on commit 257a7ee8, 25 Nov). The step d re-run from main is still open (A-134). Hardware work is gated by A-094 (overdue since 17 Nov).
- **Software merged to main:** app UI (4.A6, 4.A6b, 4.F7, 4.F7b), tips and the premium dashboard (4.A6, 4.B4 slices 2 to 3, 4.B4b), the bench chain (4.B7, #201 and later bench fixes), the test plan (5.1), and the cloud functions for api-keys and the daily series (4.B2d, 4.B4b).
- **Cloud functions are merged but not deployed** (A-146, A-152 open on 27 Nov). They are not live.
- **Done per Definition of Done (TEAM §4): 0.** Merged items stay In review until deploy and bench evidence exist.

## 2. Planned vs done

| Item | Plan on 23 Nov | Status on 27 Nov |
|---|---|---|
| Committed agent builds | 4.A6 (Leo), 4.B5 (Sana), 5.1 (Ines) | 4.A6 and 5.1 merged; 4.B5 (PR #170) not in the 27 Nov merged list, verify |
| Other committed tasks | 4.A7, 4.A8, 4.W4, 5.6, 5.9, 6.2, 6.3, 6.7 | 4.A8 merged; 4.A7 not started; 5.6 waits on deploy; 4.W4, 5.9, 6.2, 6.3, 6.7 not visible in the repo, check the Plan sheet |
| At risk (A-094 or bench) | 4.P6, 4.E5, 4.E4, 5.2 to 5.5, 5.7, 5.8, 5.10, 6.1, 6.4 to 6.6 | Still blocked by A-094 or the bench |
| Pulled in during the sprint | none | 4.B4 slices, 4.B7, 4.F7, 4.F7b, 4.B2d, 4.B4b, 4.A6b |
| Out of sprint by decision | 4.P4, 4.P5, 4.F5, 4.AI3 | Out (A-124: perfboard scope, PCBA later) |

Counting the 11 committed items: 3 merged, 1 not started, 1 deploy-blocked, 6 not verifiable from the repo. The planning was too wide for the bench, and two builder briefs were written from stale Plan rows (see 3.2).

## 3. Agent time (measured by the harness, from the daily reports)

| Slice | Agent min | Own human estimate (h) |
|---|---|---|
| 4.A6 build (Leo, 23 Nov) | 5.3 | 6 |
| 4.A6 fix round (Leo, 23 Nov) | 2.0 | 1.5 |
| 4.B5 build (Sana, 23 Nov) | 9.7 | 8 |
| 5.1 test plan (Ines, 23 Nov) | 8.8 | 6 |
| 4.A6b, two rounds (Leo, 26 Nov) | 26.0 | 7.5 |
| 4.F7b, two rounds (Mira, 26 Nov) | 25.5 | 5 |
| CI-YAML-26 (Kai, 26 Nov) | 21.1 | 1.5 |
| Sprint total, 70 runs, Lead and catch-up excluded | 388 | 216 |

- **Ratio:** 1.79 agent min per estimated human hour for the sprint (27 Nov report). Daily values were 1.49 (24 Nov) and 2.84 (26 Nov). The 26 Nov report quoted 2.45 sprint-to-date, which the 27 Nov total does not reproduce. This is unresolved and tied to A-147.
- **Planning value 1.25 is not supported by S4 data.** Keep it for customer quotes until A-147 is decided.
- **Slice rule (5 agent min):** 4.B5, 5.1, 4.A6b, 4.F7b and CI-YAML-26 each went over 5 min in total. The two multi-round slices (26 min and 25.5 min) should have been split.

## 4. What went well

- **Bench failures were traced to root causes from artifacts.** The connect failure had three causes: a wrong advertised service UUID (#212), a board state that never moved to session (#215), and a second handshake after Wi-Fi apply (#219). Each was fixed with the evidence shown in the PR.
- **Review and QA caught real defects before merge:** the QA FAIL on FR-P01 wording (4.A6), a citation that pointed at a missing line (PR #167), the 30 vs 23 test-count drift (5.1), and a CI parse error (CI-YAML-26).
- **The CI flake on a cold Jest cache was fixed by a shared setup.**
- **Publishing discipline held:** drafts only, no post sent without approval (A-125 gating).
- **Owner decisions were answered quickly** on 25 Nov (A-139, A-140, A-142, A-144), which unblocked merges that day.
- **Extra rounds were logged** with agent minutes and own estimates, per standing order 2.

## 5. What went badly

1. **Sprint goal missed on the bench.** The first reading never shows on screen, and the calibration points are placeholders (dry 2800 and wet 1200 both clamp to 100 %).
2. **Stale Plan rows.** Plant rows were stale twice, so builders re-did merged work. On 23 Nov the 4.B4 HTTP endpoint was not on main although the brief said it was. On 27 Nov two briefs (4.A6b, 4.F7b) pointed at merged work and both runs stopped as no-ops.
3. **Merged is not Done.** 11 items merged, none Done. Cloud deploys waited on owner decisions (A-146, A-152), so the work is not live.
4. **CI broke silently.** An unquoted step name with ": " broke the whole CI parse (PR #228). The cold Jest cache flake cost a fix round before the shared setup.
5. **Git hook bypasses and a refusal.** One commit set a hook override (PR #230), a `-c` override was refused on 4.B5 and retried with hooks on, a classifier refused one commit and push in a worktree, and the ADR push was refused by the permission check (A-150). Nobody has a written rule for what to do on refusal.
6. **Bench Pi /tmp was full** (453 MB RAM disk). It blocked the bench until cleanup (A-149).
7. **The bench flash step fails with no captured reason.** `docs/bench-pi.md` already names one known cause (a serial reader on the port), but the step did not capture its output, so the next person had to guess.
8. **Google Doc reads for the requirements exceeded the inline limit.** The requirement text was not read in full in one call.
9. **Hardware measurements came from the owner, not from agents**, which is correct under TEAM §5. It means the bench queue depends on owner time: A-094 was overdue for 10 days by 27 Nov.
10. **An organisation spend limit stopped three agents on 24 Nov.** Pushes after the reset changed three PR heads, so verdicts had to be re-quoted on new heads.
11. **The retro slipped.** It was planned for Friday 27 Nov and carried to Mon 30 Nov planning (second slip after S2).

## 6. What we change in Sprint 5

1. **Check origin/main before every brief.** Confirm the task is not merged and its base is main; update the Plan row at each merge, not at Monday planning. Owner: Lead. Playbooks: lead-pm, mechanical.
2. **A feature is Done only after deploy and a smoke test.** Each deploy gets its own Plan row and approval ID, and the deploy route is named in the review before merge. Owner: Lead, cloud-ai, architect.
3. **Each bench step writes its tool output to the run artifact** (flash exit code and output, screen dump, serial line, journal). Name a bench cause only from that artifact. Add serial capture to CI (Kai's artifact PR). Owner: devops, firmware.
4. **Owner measurements in one list per session.** Air and water calibration readings (WO-firmware-4.F1 step 8) and the open A-094 checks go in one booked session with Peter. Owner: Lead, pcb, mechanical.
5. **No hook or check bypass.** If a commit or push is refused, stop and report it to the Lead; do not retry around it. Owner: devops (playbook); a TEAM §5 wording is proposed below, not made.
6. **Read long requirement docs in sections.** Export the Google Doc to a Drive file and read it section by section, quoting the section used. Owner: fullstack.
7. **Keep the bench pipeline in scope.** Plan at most one bench-dependent feature per role per sprint, and keep the perfboard path as the demo. Owner: Lead, pcb.
8. **Free the Pi before each bench run.** Clear /tmp (logcat dumps and archives) as a runbook step; document it in `docs/bench-pi.md`. Owner: devops.
9. **Retro on the sprint review day.** Friday 27 Nov was the planned day; carry only with a named reason. Owner: Lead.
10. **Keep 1.25 for quotes until A-147 is decided, and re-measure in S5.** Owner: Lead.

## 7. Playbook edits (this PR)

| Role | Rules before | Added | Notes |
|---|---|---|---|
| lead-pm | 12 | 2 | S4 planning accuracy section added |
| architect | 39 | 2 | |
| cloud-ai | 25 | 2 | |
| devops | 25 | 2 | Rule 24 formatting fixed (two blocks merged into one) |
| firmware | 31 | 2 | |
| fullstack | 18 | 2 | |
| qa | 35 | 2 | |
| pcb | 25 | 2 | |
| mechanical | 22 | 2 | |
| pr-social | 55 | 2 | Now 57, under the ~60 limit |

No rule was removed. Cross-role duplicates (the ancestry check, no PR numbers in public text) are kept in each role's file, as TEAM §8 asks for cross-role lessons. HR and UI/UX playbooks are not touched.

## 8. Proposals for Arsany (not made by this PR)

- **TEAM §5 wording:** "Never disable git hooks or bypass a check to get a commit or push through. A refused commit or push is reported to the Lead." (Section 6, item 5.)
- **TEAM §7:** retro timing if a Friday retro cannot run (section 6, item 9).
- **A-147:** the planning factor for customer quotes (section 3).
- **Bench flash capture:** a capture requirement for the flash step (section 6, item 3).

## 9. Data gaps and discrepancies

- The Agent Log is in the sheet, not in the repo. Minutes above come from the daily reports 23 to 27 Nov.
- 26 Nov reported 2.45 min per human hour sprint-to-date; the 27 Nov total gives 1.79. Not reconciled.
- 4.B5 (PR #170): not in the 27 Nov merged list. Check its state before the S5 plan.
- The Google Doc inline limit, the Jest cold-cache fix and the bench flash issue are recorded here as reported in the sheet and PR history. They are not all visible in this repo (the Jest fix is in the CI setup, not checked here).
