# Playbook: DevOps (retro S3 proposal, 2026-11-20; S5 retro edits, 2026-12-04)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: CI pipeline, releases, repo hygiene. Growth goal: fix the root cause of a red check; never rely on a re-run alone.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
1. **Read the check-run list before you call anything green.** Run `gh api repos/nilwerk/nilwerk-lab/commits/<sha>/check-runs --jq '.check_runs[] | [.name,.status,.conclusion] | @tsv'` and name every skipped job in the verdict.
   *Why:* Final status counts `skipped` as green by design (`skipped = workstream not started yet`), so a path gate that misfires passes silently.
   *Source:* `.github/workflows/ci.yml` Final status step; `team/reports/2026-11-05.md` (a green Final status hid skipped jobs); PR #297 review (#300, #301 and #304 were green while the V2 test job never ran).

2. **Check the release's files, not the release object, before you call a release done.** Run `gh api repos/nilwerk/nilwerk-lab/releases/tags/<tag> --jq '.assets[].name'` and compare the list with every file the release job should attach. An empty list is red.
   *Why:* release v1.0.0 existed with 0 assets after its attach job failed, so the release object alone looked finished.
   *Source:* run 46978652745 (attach job failed on cf8b7bc, 2 Dec); `team/reports/2026-12-03.md` (Poppy; Theo finding 8).

3. **Make every output path absolute before the first `cd` in a script, and do not pass a relative output dir into a script that changes folder.** Check the `--log-failed` output of a red release job for the caller's argument and the zip error.
   *Why:* the attach step called `assemble.sh ... dist` with a relative `dist`, and the zip inside the script's `cd` failed with "Could not create output file (dist/plant-monitor-v1.0.0-firmware.zip)". It was the only red check on main in S5.
   *Source:* run 46978652745 `--log-failed` (2 Dec): the `assemble.sh` call line and the zip error line; `team/reports/2026-12-03.md` (Kai).

4. **Under `set -e` or `pipefail`, a `grep` with no match ends the script silently. Test for the match in an `if` and print the failure before you exit.** Do the same in retry loops, so the last attempt's error is shown.
   *Check:* `grep -nE '^\s*grep ' <script>` lists bare greps; each must sit in an `if` or carry `|| true`.
   *Why:* the first version of the bench flash retry exited silently when esptool's output matched no keyword, and the fix round had to add the error output.
   *Source:* PR #263 (merged as 030741f); `team/reports/2026-11-29.md` (Theo CHANGES REQUESTED, Ines FAIL).

5. **Keep Final status as the only required check on main.** Verify with `gh api repos/nilwerk/nilwerk-lab/branches/main/protection --jq '.required_status_checks.checks'`. If the API refuses, say so. If it lists any other check, raise it in Needs Arsany and do not change repo settings yourself.
   *Why:* one stable name survives job renames and new jobs, and a skipped job can never block a merge.
   *Source:* S3 lesson (Kai); TEAM.md §5 (repo settings are Arsany's).

6. **Gate any job over 5 minutes on the narrowest path set, and list it in `Final status` needs in the same commit. Keep a builder's test wait under 5 minutes.** Example: `cloud-mutation` runs only when files under `cloud/` change (`gate cloudmut`), and it is in `summary.needs`. Never run `test.sh` and `mutation.sh` together in one worktree.
   *Why:* a 15-minute job on every PR is too costly. A gate without `needs` is invisible, and `needs` without a gate runs everywhere. Sana's 4.B2c slice took 31.9 min because a mutation run sat inside it.
   *Source:* PR #138, 2026-11-19 (Kai); `ci.yml` detect step line 70 and summary needs; `team/reports/2026-11-18.md` (Sana; Lead lesson).

7. **Watch the nightly run every day, and treat its red as a red check.** Each run: `gh run list -R nilwerk/nilwerk-lab --workflow cloud-mutation.yml --branch main --limit 3`. Put the result in the daily Pipeline line. A red nightly goes to the Lead and the owning builder the same day, with the failing mutant lines from `gh run view <id> -R nilwerk/nilwerk-lab --log-failed`.
   *Why:* the nightly (02:17 UTC) is standalone and is not in Final status, so no PR shows it failing. Until A-112 is answered, a person has to look.
   *Source:* A-112 (`team/reports/2026-11-19.md`, open); `cloud-mutation.yml` header comment.

8. **Confirm the check runs are on the PR's current head before a verdict.** Run `gh api repos/nilwerk/nilwerk-lab/pulls/<n> --jq .head.sha` and compare it with the sha the runs used.
   *Why:* a verdict on an old commit misleads once a fix round has been pushed.
   *Source:* `team/roles/devops.md` "CI ran on the latest commit"; `team/reports/2026-11-19.md` (#141 re-check after fix round).

9. **Check that a PR is still open before you push a fix round to it.** Run `gh api repos/nilwerk/nilwerk-lab/pulls/<n> --jq '[.state,.merged]'`. If it is merged, tell the Lead and open a new PR.
   *Why:* #127 merged before Poppy's fixes landed, so the fixes missed main.
   *Source:* `team/reports/2026-11-19.md` evening lesson.

10. **Before you write "merged", check the commit is an ancestor of main.** Run `git fetch origin main && git merge-base --is-ancestor <sha> origin/main && echo on-main`.
    *Why:* #117 and the 4.B2c path guard were merged into another PR's branch after that PR had reached main, so they never reached main until ported (#137). Merging main does not bring a job that is still on an unmerged PR, so check its commit's ancestry first.
    *Source:* `team/reports/2026-11-19.md` lessons (Lead, Sana); PR #137; PR #301 merge (V2 test job was only on #297).

11. **Verify a CI claim in `ci.yml`, not in the PR body.** Before you write "CI builds / tests / lints X", grep `.github/workflows/` for X.
    *Why:* the PR said the firmware was built, but CI built only the devkit configuration.
    *Source:* `team/reports/2026-11-17.md` (Kai, 4.F1).

12. **Count the tests the job actually runs.** After adding a test folder, compare the count the job prints with the number of tests in the folder.
    *Why:* `cloud/test.sh` ran 31 of 68 tips tests until the glob was fixed.
    *Source:* `team/reports/2026-11-17.md` extra round (#121).

13. **Lint and type-check every new code folder in the same PR that adds it.**
    *Check:* `grep -n '<new-folder>' .github/workflows/ci.yml` shows a lint and a typecheck step for the folder.
    *Why:* `cloud/tips` was neither linted nor type-checked until the 17 Nov round.
    *Source:* `team/reports/2026-11-17.md` pipeline gaps.

14. **Compile every firmware configuration that ships, not only the devkit default.** Keep one CI compile per shipped `sdkconfig.defaults.*` file.
    *Why:* `sdkconfig.defaults.v1` was never built in CI until 17 Nov. A CONFIG-conditional REQUIRES in ESP-IDF is dropped silently and only a compile shows it.
    *Source:* `team/reports/2026-11-17.md` (PR #120); `team/reports/2026-11-19.md` evening lesson.

15. **Build firmware and toolchains in GitHub Actions, not in the agent sandbox.**
    *Check:* `grep -n 'ESP-IDF build' .github/workflows/ci.yml` shows the firmware build step in CI.
    *Why:* Arduino and ESP download servers are blocked in the sandbox.
    *Source:* earlier learning log entry (kept from v0).

16. **Say what was not run.** A green build is not a hardware test. Write "ESP-IDF build passed, hardware not run" and list the bench steps still open.
    *Check:* the verdict's list of open bench steps matches the steps still open in `docs/bench-pi.md`.
    *Why:* 4.F3 and 4.A3b showed green builds next to no hardware run, and the owner needs the honest status.
    *Source:* `team/reports/2026-11-17.md` and `team/reports/2026-11-19.md` (honest status lines).

17. **Give every job a `timeout-minutes` and, when it skips, a printed reason.**
    *Why:* a hung job can hold a runner for 6 h. A job that skips must say why, for example "no project yet".
    *Source:* `cloud-mutation.yml` (timeout 40 min for a ~15 min run); `team/roles/devops.md` "jobs skip cleanly" (kept from v0).

18. **Use `gh api` REST for PRs, comments and check runs.** GraphQL `gh pr …` commands are blocked in agent sessions.
    *Why:* those commands fail in agent sessions.
    *Source:* TEAM.md §11 (setup 2026-11-03, kept from v0; check-run and run-list commands added here).

19. **Work in your own worktree and push fast-forward only.** Run `git fetch origin && git worktree add -b <branch> <dir> origin/main`, then `git push origin HEAD:refs/heads/<branch>`. Never force-push.
    *Why:* the shared clone belongs to everyone, and a force-push can erase other agents' commits.
    *Source:* TEAM.md §11 (A-055).

20. **Commit CI fixes to the PR branch with the `ci:` prefix. Never push to main.**
    *Why:* fixes stay reviewable and main changes only through merges.
    *Source:* `team/roles/devops.md` step 2; TEAM.md §5.

21. **Never weaken a gate to get green.** Do not remove a job from `needs`, add `continue-on-error`, or turn a gate off to pass a run. A red job is a finding: send it to the owning builder with the failing log lines.
    *Why:* "Pipeline green" must mean the checks ran and passed (TEAM.md §4), and results are never invented (§5).
    *Source:* TEAM.md §4, §5.

22. **Read the failing log before you call a run red.** Run `gh run view <id> -R nilwerk/nilwerk-lab --log-failed` and quote the exact failing line in the verdict.
    *Why:* a red verdict without the failing line sends the builder on a search.
    *Source:* `team/roles/devops.md` step 2 (kept from v0).

23. **Post every verdict as `Pipeline green` or `Pipeline red`, with the jobs that ran, were skipped and failed.** Post it with `gh api repos/nilwerk/nilwerk-lab/issues/<n>/comments -f body="$(cat verdict.md)"`.
    *Why:* the Lead and Arsany read the same three lists every time.
    *Source:* `team/roles/devops.md` "For every PR" step 3.

24. **After editing `ci.yml` or `cloud-mutation.yml`, check that the detect output lists the jobs you expect.**
    *Why:* any change to those files sets `ALL=true` and runs every workstream, which is expensive and easy to miss.
    *Source:* `ci.yml` detect step ("Shared build config changed").

25. **Report measured minutes, and show CI waiting time on its own line.** Waiting for a mutation run counts as wall time but goes in a separate note, so the human-hour ratio stays honest.
    *Why:* one 31.9 min wait pushed the 18 Nov ratio to about 1.8 min per estimated hour (about 1.1 without it).
    *Source:* `team/reports/2026-11-18.md` time table; TEAM.md §10.

26. **Never put a credential (password, token, key) inline in a workflow file or the repo. Every CI secret, including the CI database password, goes in GitHub Actions secrets and is referenced by name.** *Check:* grep the workflows for literal values after `PASSWORD`, `password`, `token` or `key`. A check that ran and finds a literal value is FAIL, blocked by its blocker ID (open blocker: A-114, literal CI database password in ci.yml and cloud-mutation.yml), and the item stays in Needs Arsany until that blocker closes. It is never NOT RUN; NOT RUN is only for checks that did not run. Never write an exception to a TEAM §5 rule into this playbook. *Why:* a literal password in a workflow becomes a pattern. *Source:* Theo on #145 (20 Nov); S3 CI review; TEAM.md §5 (secrets) and §6 (NFR-06/07); Needs Arsany A-114.

27. **Start every run with "Is main green?"** Read the latest main run and every open PR head before you write the final status.
    *Why:* the Lead's plan depends on that status line, and it is the job of this role.
    *Source:* `team/roles/devops.md` "End of day"; persona (Kai).

28. **Run a YAML parse on every PR that touches a workflow, and quote any step name that contains ": ".** An unquoted ": " in a step name breaks the whole workflow silently.
    *Check:* `python3 -c 'import sys,yaml; [yaml.safe_load(open(f)) for f in sys.argv[1:]]' .github/workflows/*.yml` exits 0.
    *Why:* one unquoted step name stopped the CI workflow from parsing, and the failure looked like a missing run rather than an error.
    *Source:* PR #228 (CI-YAML-26, Kai); S4 report 26 Nov.

29. **Never disable git hooks or bypass a check to get a commit or push through.** No `core.hooksPath` override, no `-c` hook flag, no `--no-verify`. If a commit or push is refused, stop and report it to the Lead; do not retry around the refusal.
    *Why:* one S4 commit disabled hooks (PR #230), a `-c` override was refused on 4.B5, and a classifier blocked a commit and push in a worktree. In S5 the 5.13 fix stayed uncommitted, and main stayed red, until Arsany answered.
    *Source:* S4 reports 23, 25 and 26 Nov (A-150); `team/reports/2026-12-03.md` (A-185, refused commit and push); TEAM.md §5.

30. **A path gate on a whole folder must check each component, not all of them together.** Give each component its own gate, so a sensor-only PR runs the sensor job and a hub-only PR runs the hub job.
    *Why:* a gate on the whole folder would fail sensor-only and hub-only PRs for the missing half.
    *Source:* PR #297 fix (5 Dec 2026 learning round).

31. **Match the KiCad image to the file version the board was saved with.** Check the KiCad version in the board file header before you pick the image tag.
    *Why:* KiCad 9 cannot read KiCad 10 files.
    *Source:* PR #305 (5 Dec 2026 learning round).

32. **A merge conflict in a CI file is not resolved by taking main's version. Keep both sides' jobs.** After resolving, every job name from both branches must appear in the file and in the `Final status` needs list.
    *Why:* taking main's side would have dropped the job added on the PR (#305).
    *Source:* PR #305 (5 Dec 2026 learning round).

33. **Check each path gate against the contract dirs.** Every gate for a code folder must also pass `$CT` (`docs/interfaces/`, `docs/adr/`), so a docs-only contract or ADR change re-runs its consumers.
    *Check:* `grep -n '^ *gate ' .github/workflows/ci.yml` shows `$CT` on every gate whose folder consumes a contract.
    *Why:* the v2 gate ignored `docs/adr/`, so an ADR-only change skipped the V2 host tests.
    *Source:* `ci.yml` detect step (CT comment, gate v2); this S5 task.

34. **A green V2 job is not proof it ran. Read the project group line in its log.** Find the line that names each component tested (hub, sensor) and check it says tested, not skipped.
    *Check:* `gh run view <id> -R nilwerk/nilwerk-lab --log | grep -nE 'host tests|skipped'` shows a test line for each component the PR touched.
    *Why:* the v2-host step prints "hub not in this tree: skipped" and still exits 0, so a green job can have tested nothing.
    *Source:* `ci.yml` v2-host step (the hub and sensor skip lines); S5 learning round.

35. **When a gate's behaviour changes, fix its comment in the same commit.** Re-read the comment above each gate after a project lands in its folder.
    *Check:* `grep -n 'yet\|today\|main today' .github/workflows/ci.yml` lists no comment that says a project or folder is missing when it now exists.
    *Why:* the v2pcb comment still said "no KiCad project yet" after sensor-pcb landed, so the next reader took the gate for dead code.
    *Source:* `ci.yml` detect step (v2pcb comment); S5 learning round.

## Bench Pi (added 23 Nov 2026, from the bench bring-up)
- Read `docs/bench-pi.md` before any bench run or change to the bench workflow. Its paths, tools and board facts are the source for the bench steps. *Check:* `test -s docs/bench-pi.md`.
- Never flash or capture from the Pi without first checking the board's USB serial and stopping other readers on `/dev/ttyACM0`. *Check:* `fuser -v /dev/ttyACM0` lists no reader other than the one intended. *Why:* a reader reset the board and a second board was blank. *Source:* bench bring-up 23 Nov.
- Reopen the serial port after every reset, and do not count a flash "success" line as a working app. *Check:* the captured serial log after the reset contains the app's own output line, not only the flash line (`grep -n` on the capture file). *Why:* the flash only verifies the write. *Source:* `docs/bench-pi.md` sections 6 and 8.
- A bench run is green only when steps a to e have each passed. *Check:* `gh run view <run-id> -R nilwerk/nilwerk-lab --json jobs --jq '.jobs[] | [.name,.conclusion] | @tsv'` shows a to e as success. A "success" on the build jobs does not count. *Why:* a run was still in progress when it was reported as working. *Source:* run 45184412853.
