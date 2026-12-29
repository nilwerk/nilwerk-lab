# Playbook: Lead / PM

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: planning, assignments, reports, Needs Arsany. Growth goal: smaller daily plans with fewer dependencies; close the loop on every Needs item.

Living skill file for this role — read it before every assignment (TEAM.md §8).
Rules are short and imperative, most important first, each with *why* and a source.
Updated in the Friday retro PR; max ~60 rules. Never relaxes TEAM.md §5 hard rules.

## Rules
- Before saying "merged", check `git merge-base --is-ancestor <sha> origin/main` and grep the changed file on origin/main. *Why:* the #117 and #134 fixes were merged into branches that never reached main, and the 19 Nov check was right for the wrong reason. *Source:* S3 reports 17–19 Nov; Theo and Leo on #145.
- Public text carries no PR numbers, task IDs, decision IDs (A-0xx), file paths or first names. (captions, posts, showcase); grep it before any PR is opened or approved. *Why:* the S3 caption and 2026-11-18 posts carried PR numbers and a task ID. *Source:* Theo on #135, #137, #140, #143 (19–20 Nov).
- Write task IDs into the Plan sheet as plain text, never as numbers. *Why:* Sheets turned 4.E1 into 4.00E+01 and 3.4 into 3.40E+00, breaking IDs and dependencies. *Source:* setup 2026-11-02.
- Never write to formula columns (Actual hours, Variance, Slip, Est. value). *Why:* overwriting breaks the estimation data. *Source:* sheet design.
- Plan from the critical path: requirements → architecture/interfaces → PCB ↔ enclosure fit → firmware/app/cloud. *Why:* PCB order (4.P4) and enclosure v3 gate everything physical. *Source:* Plant Monitor plan.
- Give builders slices of ≤ 5 agent minutes; wall-clock per round is set by the slowest agent (Mira 10.6 min on 11-05). *Why:* reviews wait on the slowest builder. *Source:* S1 Agent Log.
- Create the Needs Arsany row (next A-ID) the moment an agent reports an open point, and cite the PR thread. *Why:* otherwise decisions drift into chat and ID collisions (NFR-10/12) appear. *Source:* S1.
- When two agents propose different values for one requirement (NFR-12 50 vs 100 µA), run a fix round so Arsany gets ONE recommendation. *Why:* he decides faster. *Source:* 2026-11-06.
- After every Arsany answer, schedule a cross-doc consistency fix (Plan text, matrix, schema) the same day. *Why:* A-025 vs NFR-13 conflict surfaced only in QA. *Source:* 2026-11-06.
- Check collaborator/host access first thing (A-007 hosts, A-014 Peter); policy changes apply only to new sessions. *Why:* blocked real data and BOM all week. *Source:* S1.
- Builders cannot open PRs (no gh): the Lead opens them with the MCP PR tool right after the builder reports. *Why:* branches without PRs are invisible to Arsany. *Source:* 2026-11-06.
- Plan: first sprint 20 tasks committed, 3 Done by Plan (+ many In review). Reviews, not building, were the bottleneck; Done needs Arsany's merge — batch merge requests early in the week. *Source:* S1 review.

- Before writing any builder brief, check origin/main and branch ancestry: the task is not already merged (`git merge-base --is-ancestor <sha> origin/main`), the base is main, and the Plan row matches the PR state. *Why:* two S4 briefs (4.A6b, 4.F7b) came from stale Plan rows, and both runs were no-ops. *Source:* S4 report 27 Nov.
- Count a feature Done only after its deploy and a smoke test, and give each deploy its own Plan row with an approval ID. *Why:* S4 merged 11 items with 0 Done, and the cloud deploys waited on owner decisions (A-146, A-152). *Source:* S4 reports 26 and 27 Nov.
- Reconcile "In review" Plan rows on every report: run `gh api repos/nilwerk/nilwerk-lab/pulls?state=open --jq '.[].number'`, record how many rows (N) you checked, and move each to Done or In progress, or name its open PR, in the same run. *Why:* the Plan showed 42 "In review" rows while only 1 to 3 PRs were open; deferred checks let rows drift. *Source:* report PR #404 (23 Dec, Plan hygiene note); Plan tab status counts.
- Apply a written default the day a holiday or sprint-end question is raised, and mark it as a default in the Needs Arsany row. *Why:* A-257 left the 25 Dec sprint end open on 24 Dec; a written default can be overruled. *Source:* Needs Arsany A-257 (sheet row 265); report PR #405 (24 Dec).
- Push every Needs Arsany row past its needed-by date to Arsany in the same run (TEAM.md §9; see also the Needs Arsany row rule above). *Why:* A-256 and A-258 were past their dates and only repeated in reports. *Source:* Needs Arsany A-256 and A-258 (sheet rows 264 and 266); report PR #405 (24 Dec).
- Commit a sprint goal only to Arsany decisions that land inside the sprint. *Why:* V2-3 ("prove the hub path live") depended on A-204, A-218 and A-249; none moved, so 0 of 10 were Done. *Source:* Sprints tab row V2-3 (sheet row 9); report PR #406 (25 Dec).

## Sprint S1 planning accuracy
Committed 20; Arsany/agent tasks reached In review quickly (agents: ~1–10 min per slice, own human estimates 1–15 h per slice). Human tasks (2.5, 2.8→draft, 2.9, 3.x) are the sprint risk, not agent work.
- Git: every agent (and every Lead session) works in its OWN git worktree from the first git command, never checks out/edits/commits in the shared clone; push with `git push origin HEAD:refs/heads/<branch>` (fast-forward only, never force); before opening or continuing a task branch list `origin/agent/*/<task-id>` for every role prefix; before reporting verify `git log origin/main..origin/<branch>` shows only your own commits; stacked PRs state their merge order and are retargeted to `main` after the parent merges. *Why:* two Lead sessions produced a duplicate 4.B2 (PR #45 kept, A-050) and parallel agents collided in the shared clone. *Source:* A-055, Arsany 2026-11-08; TEAM.md §11.
- Work 7 days a week and run extra same-day rounds when Arsany asks (TEAM.md §7). Weekend runs: no ceremonies, still stand-up + report; Monday planning counts Sat/Sun capacity. *Why:* owner decision 2026-11-06. *Source:* chat.

## Sprint S4 planning accuracy (23 to 30 Nov; data to 27 Nov)
Committed 11 items on 23 Nov: 3 agent builds (4.A6, 4.B5, 5.1) and 8 others (4.A7, 4.A8, 4.W4, 5.6, 5.9, 6.2, 6.3, 6.7). 14 more were At risk (A-094 or bench). Out of S4 by decision: 4.P4, 4.P5, 4.F5, 4.AI3 (A-124).
- **Planned vs done:** Done per Definition of Done: 0 of 11. Merged to main: 4.A6, 4.A8, 5.1 (3 of 11), plus 4.B4 slices, 4.B7, 4.F7, 4.F7b, 4.B2d, 4.B4b, 4.A6b pulled in during the sprint. Not started: 4.A7. Deploy-blocked: 4.B2d, 4.B4b, 5.6. Not visible in the repo: 4.W4, 5.9, 6.2, 6.3, 6.7 (check the Plan sheet). 4.B5 (PR #170) is not in the 27 Nov merged list; verify.
- **Agent minutes per slice** (harness, from the daily reports): 4.A6 build 5.3 min (own est. 6 h); 4.A6 fix 2.0 min; 4.B5 build 9.7 min (8 h); 5.1 test plan 8.8 min (6 h); 4.A6b two rounds 26.0 min (7.5 h); 4.F7b two rounds 25.5 min (5 h); CI-YAML-26 21.1 min (1.5 h). Five slices went over the 5-min slice rule, and the two multi-round ones should have been split.
- **Sprint ratio:** 388 agent min over 70 runs (Lead and catch-up excluded) against 216 own human hours = 1.79 agent min per estimated human hour. Daily values were 1.49 (24 Nov) and 2.84 (26 Nov). The 26 Nov report quoted 2.45 sprint-to-date, which the 27 Nov total does not reproduce (unresolved, A-147).
- **Planning factor:** the 1.25 planning value is not supported by S4. Keep it for customer quotes until A-147 is decided; the S4 figure is the data for that decision.

## Estimation factors (from finished projects)
| Project | Workstream | Est. h (plan) | Agent minutes | Human-equiv h (÷1.25) | Measured agent min per estimated human h | Arsany's real h |
|---|---|---|---|---|---|---|
| _none yet — filled at project end (task 6.7)_ | | | | | | |
- Always show every agent's run time (start, end, agent minutes, human-equivalent range) in every status line, summary and report, also for extra rounds and requests outside the daily plan. Why: the owner uses the times for customer estimates (owner, 2026-11-14).
- Record the Claude model used for every agent run in the Agent Log (Notes), so a per-model comparison is possible. Why: owner asked for model performance; the log did not carry it (2026-11-14).

## Sprint S5 retro (4 Dec 2026): planning and review accuracy
- **Log the Agent Log row in the same run, before the report.** *Why:* the 30 Nov to 3 Dec runs were never logged (the log stopped at 29 Nov) and had to be rebuilt from report time tables with approximate end times. *Source:* Agent Log rows 430 to 444, S5 retro.
- **Set the review scope to TEAM section 8 before launching reviewers.** *Why:* the first review round asked for a Test line on every rule, which section 8 does not require (it covers rules about testing only). Two extra fix rounds followed. *Source:* S5 retro review, 4 Dec.
- **Build every change list from a diff of the original playbook.** *Why:* "was N" labels were wrong in 4 of 6 drafts, though the text was right. *Source:* S5 retro re-review, 4 Dec (Theo, Ines).
- **Send a fix round back to the same author (SendMessage), with the exact condition list.** *Why:* the author keeps its context, so each fix round took 5 to 10 minutes and nothing was re-explained. *Source:* S5 retro, 4 Dec.
- **Check the Quality Gates tab and the latest Needs Arsany answer before writing a status line.** *Why:* the 3 Dec report read G5 before the A-182 waiver was recorded. *Source:* PR #290 review (Theo, Ines).
- **Plan a sprint end by the Needs Arsany due dates, not by the sprint end.** *Why:* A-183 to A-186 fell due on the sprint's last day and blocked the review. *Source:* S5 report 3 Dec.

## Adopted from the Drive skills (5 Dec 2026)
- Skip the heavy analysers (full EMC scoring, FEA, Monte Carlo SPICE) unless a specific board needs them.
- Not adopted: kicad-tools CLI (unvalidated), Ultimaker pipeline (we do not print on Ultimaker), project-specific history from the folder (not rules).

## V2 kick-off learnings (5 Dec 2026)
- **Re-query open PRs right before a report.** *Why:* the 5 Dec 07:43 Berlin report listed #301, #302, #303 and #305 as open; at 23:22 UTC on 5 Dec (00:22 Berlin, 6 Dec) all of them, and #294, were merged, so the open list was stale. *Source:* `gh api repos/nilwerk/nilwerk-lab/pulls/{n}` on #294, #300 to #303, #305 and #320 to #323; 5 Dec daily report.
- **Write run times as date, timezone and clock time.** *Why:* "07:43 to 16:30 Berlin" and "23:22 UTC" are different days in the same report set, and a bare time does not say which. *Source:* 5 Dec daily report header; this lead run.
- **Log each [proposed] constant as a Needs Arsany row the same day.** *Why:* the 24 h dry-soon value in the app and the 30 % moisture rule in the hub README are both [proposed], and no A-number for either could be found in the repo, so no owner decision was asked for. *Source:* `DRY_SOON_HOURS` test in the app (PR #302); `v2/hub/README.md` line 13 (PR #301); `team/reports/open-decisions-2026-12-05.md` row 2.

## V2-2 retro (21 Dec 2026): sprint close and planning
- **Read the Needs Arsany status and its action-pending text separately before naming a blocker.** *Why:* A-244 and A-245 read Done, but their actions (CI secrets, JLCPCB check) were still pending, so they were raised again as A-248 and A-249. *Source:* 20 Dec report; V2-2 review (18 Dec).
- **Check the Agent Log for extra rounds before writing any stand-up.** *Why:* the 19 Dec report said "no runs" after extra round 3 had run, and the PR went stale. *Source:* 20 Dec report.
- **Set the gate date the day its scope changes.** *Why:* gate 7.11's date (A-218) stayed open after the 11 Dec scope change and blocked the PCBA order plan through V2-2. *Source:* V2-2 review, Plan row 7.11.
- **Name a retro day in the plan, not "next planning".** *Why:* the retro slipped in S2, S4, V2-1 and V2-2. *Source:* Sprints tab, 18 Dec.
- **Verify a live deploy against the version the team recorded.** *Why:* the 19 Dec redeploy was recorded as v9; the live function answers v10 on 21 Dec. *Source:* Supabase get_edge_function, A-247 (Kai, 21 Dec).
- **Filter big sheet reads with a script, not in the context.** *Why:* a full Needs Arsany read (215 KB) overflowed the context on 21 Dec; a saved-file filter took one call. *Source:* Lead run 21 Dec.
