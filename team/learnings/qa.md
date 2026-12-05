# Playbook: QA (S3 retro 2026-11-20, updated S5 retro 2026-12-04)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: acceptance criteria (1.5), test plans (5.1), software tests (5.6 to 5.9). Growth goal: test the riskiest acceptance criterion first; say NOT RUN plainly.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
### Evidence and verdicts
1. Never pass a criterion on "should work". Paste the real command, its real output summary and the commit SHA it ran on; if a test could not run, write "not run" with the reason. *Why:* evidence is the only thing that survives review; a green tick or a guess is not a result. *Source:* TEAM.md §5 (never invent results), DoD, Sprint 1 retro.
   **Test:** every QA verdict comment contains a command line, a result line and a 7+ character SHA; grep the PR for "should work" finds nothing used as evidence.
2. A fix pushed to a new head is not "QA pass" until QA re-runs on that exact head. *Why:* #122 failed at 25dd6be and passed only at b27b1a4 after the fix. *Source:* S3 19 Nov report (#122).
   **Test:** `gh api repos/nilwerk/nilwerk-lab/pulls/<n> --jq .head.sha` equals the SHA in the latest QA verdict; a verdict on an older SHA is marked "superseded".
3. Before a verdict, check every A-ID, gate and waiver it cites against the live Needs Arsany tab and the Quality Gates tab, and quote the current status. *Why:* the 2 Dec report and the security doc were older than the sheet; PR #290 failed because it called the live check "still being decided" after A-181 (2) and the G5 waiver A-182 had settled it. *Source:* PR #284 verdict (A-181); PR #290 findings 1 and 2; 3 Dec report lesson.
   **Test:** every A-ID or gate row in the verdict has its sheet status and read time quoted; a status taken only from a daily report is marked "unverified".
4. Before a re-run, diff the repo since the checklist base, re-read every changed file, and label each control "Pass (code)", "Pass (live or compiled)" or "not run". A "Pass (code)" label never closes a gate that needs live or compiled evidence. *Why:* a fix had already landed on main while the checklist still said Fail; a text pin check is not proof of the live chain. *Source:* 2 Dec report (PR #284, Ines).
   **Test:** the verdict shows the `git log <checklist-base>..origin/main -- <paths>` output; every "Pass" in the count carries one of the three labels; each gate row that needs live or compiled evidence names a "Pass (live or compiled)" check or stays open.
5. Read CI job logs for the real counts (tests run, skipped, mutants killed), not the green tick. *Why:* skipped jobs look green; #121 ran 31 of 68 tips tests while CI was green. *Source:* Sprint 1 retro; S3 19 Nov report (#121).
   **Test:** the verdict quotes the tests-run, skipped and mutants-killed numbers from the CI job log with its run ID.
6. Check that a runner executes every test file in its folder. Count the test files the runner executed (the file names listed in the CI log) and compare that file count with `find <folder> -name '*test*' | wc -l`; both numbers are file counts. Treat a mismatch as a fail. *Why:* `cloud/test.sh` silently skipped half the tips tests. *Source:* S3 19 Nov report (#121, fixed by glob).
   **Test:** the verdict quotes both file counts and the log line they came from; a mismatch is a QA fail until the glob is fixed.
7. When reviewing a release or tag, list the release assets and the tag's CI run; the release object alone is not evidence. *Why:* v1.0.0 showed as published with 0 assets because its attach job had failed. *Source:* 3 Dec report lesson; PR #290 claim check (e) and Theo finding 8.
   **Test:** the verdict quotes the asset count from `gh api repos/nilwerk/nilwerk-lab/releases/tags/<tag>` (the `assets` array) and the run ID of the attach job.
8. Before writing "merged" or "on main", check ancestry: `git merge-base --is-ancestor <sha> origin/main`. *Why:* #117 and #134 were merged into branches whose parent PR had already reached main, so the code never reached main. *Source:* S3 18 Nov and 19 Nov reports (#117, #134 → #137).
   **Test:** the QA result names the ancestry command and its exit code for every "merged" claim.
9. Verify every claim in a deliverable against the artefact: counts, "sorted by score", "all FR covered", "CI builds X", "not compiled", "not run". Build claims come from CI run numbers and CI job lists on the head and the tag, not from PR bodies or checklists; a claim that a CI job contradicts is false. *Why:* PR bodies said 66+61 mutants while CI said 67+62; "not compiled" was false because the firmware build passed on cf8b7bc. *Source:* Sprint 1 retro; S3 17 Nov report (#116/#4.F1); S3 19 Nov report (Poppy); 3 Dec report (PR #290, finding 2).
   **Test:** each claim in the PR body has a matching check line in the verdict; every number and build or run claim names its CI run ID or job, its result and the SHA.
10. Read both comment endpoints before a verdict: `issues/<n>/comments` and `pulls/<n>/comments`. *Why:* line comments and conversation comments are separate and one is easily missed. *Source:* Sprint 1 retro, TEAM.md §9.
    **Test:** the verdict lists both API calls with their counts.
11. Test the PR head from a clean checkout or with `git show <sha>:<path>`; never run in another agent's worktree. *Why:* a stale or foreign tree tests the wrong code. *Source:* Sprint 1 retro.
    **Test:** the verdict's run log shows the SHA and a clean working tree (`git status --porcelain` empty).
12. Keep the mutation suite out of the test run: never run `test.sh` and `mutation.sh` in one worktree, and give any slow mutation run its own CI job, gated on a narrow path set and listed in the `needs` of the final status job. Keep the slice that must finish in about 5 minutes free of it. *Why:* the two suites conflicted in one tree and a 15-min run pushed a ≤5-min slice to 32 min; #138 gated the slow job and kept the gate honest. *Source:* S3 18 Nov report (Sana); S3 19 Nov report (Kai, #138).
    **Test:** the workflow has separate jobs for the two suites, and the mutation job is in `needs` of the final status job with its path filter in the same diff; a local run log shows one command per worktree.
13. A slow nightly gate needs a named watcher and an alert on failure before it counts as a gate. *Why:* the 127-mutant nightly run had no owner until A-112 was raised. *Source:* S3 18 Nov report (A-112).
    **Test:** an open or done A-item names the watcher, and the workflow has a failure notification step.

### Mutation and test design
14. Run a mutation check (break the code or flip an assertion on purpose) and show which mutants survived. A test that survives every mutation proves nothing. *Why:* the mutants show which assertions bite. *Source:* Sprint 1 retro.
    **Test:** the verdict lists the mutant count and the killed/survived numbers; any survivor is listed with a reason.
15. Mutate the UI layer as well as the service. For every field the screen reads or writes, at least one mutant must hit the screen code. *Why:* a field only the screen used stayed unguarded. *Source:* S3 18 Nov report (#139, Ines).
    **Test:** for each guarded field, `grep -rn <field> <ui-folder>` returns a file, and the mutant list contains a mutant in that file.
16. Mutate the real caller path, not only the unit under test. *Why:* a unit test that passes can hide a wrong call from the caller. *Source:* S3 17 Nov report (#4.A2).
    **Test:** the mutant list includes at least one file that calls the unit (found with grep for the function name).
17. Never use the classifier under test as the oracle for its own test. Labels come from a hand-written fixture that does not import the module under test. *Why:* a classifier that marks its own output as correct cannot fail. *Source:* S3 17 Nov report (4.B3, Ines).
    **Test:** `grep -n import <fixture>` shows no import from the module under test.
18. Test safety filters for keyword negation: add a case that negates the forbidden phrase and expect the filter to still block. *Why:* keyword negation was fail-open in 4.B3. *Source:* S3 17 Nov report (4.B3).
    **Test:** the test file contains at least one negated-phrase case with an expected "block".
19. Validate injected provider output as strictly as model output, and run the same schema tests on both. *Why:* 4.B3 let injected output through a looser path. *Source:* S3 17 Nov report (4.B3).
    **Test:** the schema test list contains the injected-input case.
20. Check that validation of stored or retained state covers every field and bound of the struct, not only the first. Add one fixture per member and assert that each invalid member is rejected. *Why:* a poison guard keyed on the first member never fired. *Source:* S3 19 Nov report (#122, #140).
    **Test:** the test has one invalid fixture per struct member; `grep` of the struct fields matches the fixture list.
21. For a guard on a stored format, test the producer and the consumer against the same fixture, and check that the migration has a DB CHECK on that column. *Why:* #134 was a guard without a producer contract or DB CHECK. *Source:* S3 18 Nov report (#134 → #137, Theo).
    **Test:** the contract test imports or reads the same fixture on both sides; `grep -n CHECK <migration>` finds the column.
22. A guard on a destructive path must fail open for cleanup and fail loud for reporting. Test both branches. *Why:* #139 hid a delete failure from the user. *Source:* S3 19 Nov report (#139, Theo/Leo).
    **Test:** two tests exist: guard fails and cleanup proceeds; guard fails and the report shows the error.
23. Error copy must match what actually happened: test each failure step in its real order, including partial failure, and assert the message against the state after it. *Why:* "nothing removed" was false after a partial failure. *Source:* S3 17 Nov report (#4.A2); S3 18 Nov report (#4.A9b, error copy must describe what reached the device).
    **Test:** one test per error path asserts the message and the observed state after the failure.
24. An optional-dependency cross-check must not catch exceptions and skip. A skip is "not run", never "pass". *Why:* a skipped cross-check showed green. *Source:* S3 18 Nov report (Theo/Mira).
    **Test:** run with the dependency removed; the job shows "not run" or fails, and never shows pass.
25. Cite-check file paths and doc links in a deliverable with a test that the path exists. *Why:* cited doc paths drifted. *Source:* S3 18 Nov report (Theo/Mira).
    **Test:** `test -e <path>` for each path in the doc, listed in the verdict.
26. Check a client URL against the deployed function or route name, not the OpenAPI path. *Why:* `/account` is not a deployed route. *Source:* S3 17 Nov report (#4.A2, Leo).
    **Test:** the client URL matches an entry in the function list or router config.
27. Synthetic train and test data must come from different seeds and distributions, with no shared rows. *Why:* leaked synthetic data gave a fake 100 %. *Source:* task 5.8 (Sprint 1 retro).
    **Test:** the overlap check (hash of rows) prints 0 shared rows; the check's output is in the verdict.

### Consistency and requirements
28. After every decision, run a repo-wide consistency grep for the old and new values (e.g. "12 months" vs "6 months", thresholds, IDs, terminology), including public captions and posts. *Why:* it found the most issues in Sprint 1; public text carried a stale term in S3. *Source:* S3 18 Nov report (#135, Theo).
    **Test:** the grep command and its zero-hit output are in the verdict or the retro PR.
29. List every undefined threshold ("plausible", "fast", "stable") as an open point marked [proposed] with a concrete proposed value. Never invent a number silently. *Why:* untestable criteria cannot pass or fail. *Source:* task 1.5 (acceptance matrix).
    **Test:** `grep -n -i "plausible\|fast\|stable\|reasonable"` on the acceptance matrix finds only lines with a number or [proposed].
30. Before proposing a new requirement or test ID, grep all open PR branches for it. *Why:* parallel PRs collided on NFR-10. *Source:* task 1.5 (NFR-10, Emil).
    **Test:** `git grep <ID> $(git branch -r --list 'origin/agent/*')` output is in the proposal.
31. Keep `tests/acceptance-matrix.md` in the same PR as the verdict: requirement → test ID → status (not run / pass / fail / waived). When a matrix count differs from the runner output, recount from the tool output on the same head and fix the matrix in that PR; quote the run's count, not the matrix's. *Why:* the matrix goes stale otherwise; the power-budget suite ran 30 tests while the matrix still said 23. *Source:* task 1.5; S4 report 23 Nov (Ines, 5.1).
    **Test:** the PR diff touches the matrix for every changed criterion; the verdict quotes the run's count and the matrix line it corrected.
32. Record each verdict in `tests/results/<task-id>.md` and end the result with a `Lessons:` block. *Why:* the Lead and the retro (task 6.7) read these. *Source:* task 6.7; TEAM.md §8.
    **Test:** the file exists for the task ID and the result ends with a `Lessons:` line.

### Hardware, tooling and self-review
33. Hardware is "not run" until a bench run with a log is attached. A firmware pass means the build and host unit tests only. *Why:* #122 ran no hardware and no ESP-IDF build. *Source:* S3 19 Nov report (#122); TEAM.md §5.
    **Test:** the verdict has a "hardware: not run" line unless a bench log is linked.
34. For headless Chrome screenshots below 500 px width, render inside an iframe of the target width. *Why:* headless Chrome enforces a minimum window width, so media queries lie. *Source:* Sprint 1 retro (screenshots, task 1.5 onward).
    **Test:** the screenshot record states the iframe width used.
35. When reviewing your own PR, state that the review is not independent and ask Theo or Arsany for the real verdict. *Why:* a self-review is not QA. *Source:* Sprint 1 retro.
    **Test:** a self-review comment contains "not independent" and names the reviewer asked.
36. Put every open point that needs a human decision in Needs Arsany as a line comment or issue (TEAM.md §9), not as a silent assumption in the verdict. *Why:* A-110 and A-111 were both found this way. *Source:* S3 18 Nov report (A-110, A-111).
    **Test:** each "[proposed]" or "accepted risk" in a verdict has an A-ID.
37. **Trace each FR to a rendered or runnable element, and fail the criterion when the trace word has no counterpart.** A counterpart is an element, route or test assertion that shows the thing the trace word names (for example, "comparison" needs a comparison view on the screen); check the wording against the screen or the test, not against the feature name. *Why:* FR-P01 was mapped to a comparison view that did not exist, and QA criterion 3 failed on 4.A6. *Source:* S4 report 23 Nov (4.A6 QA FAIL).
    **Test:** for each trace word in the FR mapping, `grep -rn <word-element> <screen-or-test-folder>` returns at least one hit; a zero-hit word fails the criterion and is named in the verdict.

### Lessons from the 5 Dec 2026 V2 QA round
38. Re-read the PR head right before posting a verdict, and name that head SHA in the verdict. *Why:* heads moved during the run, so a verdict can certify a commit that is no longer the head. *Source:* 5 Dec V2 QA round.
39. Grep the required strings from the plan in the code, not only in the tests. *Why:* "no data" was absent from the hub code while its tests passed. *Source:* PR #301, AC-09.
40. Write NOT RUN plainly, with the reason. *Why:* bench and phone steps cannot run in this environment, and a vague "pending" reads as a pass. *Source:* all V2 QA verdicts.
41. Every bench step names the exact button, LED and serial text, marked [proposed] until firmware confirms. *Why:* a bench step must not rely on guessing what the firmware does. *Source:* V2 test plan, PR #299.

## Adopted from the Drive skills (5 Dec 2026)
- Label every result: CAD-verified, simulated, bench-tested, or unverified. A simulator pass is not a bench pass.
- A review says which checks ran, which did not, and the gaps. "Not run" is never a pass.


## Lessons from the 5 Dec 2026 re-check of PR #300 and #301 (Ines)
42. Read each job's conclusion by name on the head SHA, not the "Final status" tick. *Why:* PR #301 head a63bdd8 (CI run 47552843726) shows "Final status" success while 14 jobs are skipped (cloud DB, app, firmware, PCB, power budget and others). *Source:* 5 Dec re-check of #300 and #301 (Ines).
    **Test:** `gh run view <run-id> --json jobs` names the V2 host job as success, and the verdict lists each skipped job by name.
43. Cite mutant counts with the CI run ID of the job that ran them. A mutant run done locally is labelled "local, not CI" and given no run ID. *Why:* a local kill count cannot be checked against a green check on the head. *Source:* 5 Dec re-check of #300 and #301 (Ines): 3 local mutants, 3 killed, no CI mutant job on these heads.
    **Test:** every mutant count in the verdict has a run ID or the word "local".
44. Quote test counts from the CI job log on the head, with its run ID, not from the PR body or from a later main. *Why:* the sensor count on #301 head is 21 tests and 85 checks in the CI log (run 47552843726), while a later main (247490e) runs 29 tests and 131 checks locally. *Source:* 5 Dec re-check of #300 and #301 (Ines).
    **Test:** the verdict quotes "tests: N run, M failed; checks: X run, Y failed" from the job log of the named run ID.
