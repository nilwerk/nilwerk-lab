# Playbook: Architect (retro S3 proposal, 2026-11-20; S5 retro edits, 2026-12-04)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: system design (2.1, 2.4, 2.6, 2.8), design reviews, interface specs. Growth goal: decide in one page; write an ADR only when a decision changes.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
### Contracts and design
1. Write the interface contract (device report JSON, OpenAPI, DB SQL, MCP tool schema, BLE characteristics) before any builder codes against it. *Why:* parallel builders otherwise invent incompatible shapes and merge order breaks. *Source:* team setup; S3 #129 (BLE contract) had to land before #132 (4.F2b).
2. Keep one source per contract value (limit, row count, threshold, UUID format). Everyone else links to it, never retypes it. *Why:* a retyped copy drifts; NFR-12 was once proposed twice with different text. *Source:* Sprint 1 Agent Log; S1 PROJECT LESSONS.
3. Cite the contract by file and line and by requirement ID (FR/NFR) in builder PRs and reviews (TEAM.md §6). *Why:* a bare claim cannot be checked; a line reference can. *Source:* Sprint 1 (T-13 mismatch); TEAM.md §6 (cite FR/NFR IDs).
4. When a builder fix clarifies an edge case, update the contract in the same PR. *Why:* otherwise code and contract disagree on the next change. *Source:* Sprint 1.
5. When a new decision conflicts with an older contract, flag it to the Lead and Arsany with both references; never edit either silently. *Why:* silent edits hide scope and cost changes. *Source:* Sprint 1 (A-025 vs NFR-13).
6. A contract change needs an ADR that cites its Q-IDs, and the traceability row moves with it. *Why:* contract churn is the most expensive kind of rework. *Source:* role file (ADR rule); S3 #129 (ADR-016).
7. Check every feature against the device duty cycle (deep sleep, short Wi-Fi windows, BLE for setup only) before designing it. *Why:* a feature that needs a persistent link fails on a battery device. *Source:* Sprint 1.
8. Verify the live state (deployed function, merged commit, running service, release assets) before designing on top of it or writing "merged" or "live". *Check:* `git merge-base --is-ancestor <sha> origin/main`, the deployed endpoint or the release asset list; quote the output in the review. *Why:* documents and logs from earlier work claimed things that were not running; a commit on another PR's branch never reaches main. *Source:* earlier verification findings (smart-home logs, other project); S3 #137 (code was on a branch, not main); S3 #117 and #134 (fixes merged into other PRs' branches, 19 Nov); S5 PR #290 (v1.0.0 release showed 0 assets).
9. A "zero-cost" target lists every pay-per-use item (egress, functions, SMS, storage overage) with its free tier. *Why:* unlisted usage-priced items break the budget. *Source:* Sprint 1.
10. Check data residency, licence and version of every service and library at architecture time. Anything not verified stays marked "unverified". *Why:* late discovery forces rework; a guessed licence is a false claim. *Source:* Sprint 1; Sprint 1 (Mira, datasets).
11. Choose the smallest design that meets the requirement; list features no requirement asks for as findings. *Why:* scope creep is the usual cost driver. *Source:* role file (review check 5).

### Guards, defaults and safety
12. Make a guard on a destructive path fail open for cleanup and loud for reporting. *Why:* a guard that blocks cleanup strands data; a silent report hides failures. *Source:* S3 #139 (19 Nov).
13. Make the validation of retained state cover every index and bound member of the structure, not only the first. *Why:* checks that look at element 0 pass while later slots stay poisoned. *Source:* S3 #140 (19 Nov); S3 #122 (poison guard keyed on last_seq never fired).
14. Guard a "nothing to lose" exception that opens a safety gate against being used systematically. *Why:* an exception that is safe once can be abused on every call. *Source:* S3 18 Nov lesson (Theo, export before delete).
15. A guard on a stored format needs a contract note for the producing task and a DB CHECK constraint. *Why:* a guard alone fires only where someone remembers it; the producer and the database must agree. *Source:* S3 #134 (18 Nov lesson).
16. Write the expected values of a safety-filter test from hand-written fixtures, never from the classifier under test. *Why:* an oracle taken from the code under test only confirms what the code already does. *Source:* S3 #121 (4.B3, Ines, 17 Nov).
17. Test a keyword-based safety filter with negated inputs and treat negation as fail-open until a test proves otherwise. *Why:* a negation word can flip the meaning while the keyword still matches. *Source:* S3 #121 (4.B3, Ines, 17 Nov).
18. Validate injected provider or model output with the same strictness. *Why:* a provider is just as capable of sending malformed data as a model. *Source:* S3 4.B3 (17 Nov).
19. Trace what the default configuration does on a never-set-up device (setup flow on, nothing provisioned) before calling a default build working. *Why:* a default build that silently sleeps shows no data at all. *Source:* 19 Nov evening lesson (DevKit default build).
20. Write error copy that matches the server's step order and describes what actually happened (what reached the device, what was removed). *Why:* "nothing removed" was false after a partial failure. *Source:* S3 #117 (17 Nov); S3 #133 (18 Nov).
21. A client URL must match the deployed function name, not the API spec path. *Why:* a spec path that is not routed fails at runtime only. *Source:* S3 #117 (17 Nov, Leo).

### Build, CI and merge hygiene
22. Before a fix round, check the PR state, its base branch and whether the owner decision it depends on is answered; retarget stacked PRs to main once their base has merged. If the decision is open, carry the PR over with the decision named instead of running the round. *Why:* pushing to a merged or stacked branch loses the fix, and a round built on an open decision redoes the work. *Source:* S3 #134 (18 Nov); S3 #127 (19 Nov); S5 PR #279 (30 Nov to 1 Dec: carried over while A-178 was open).
23. State the merge order in the review when PRs depend on each other, and list any deploy as waiting for the guard PR on main. *Why:* merge order decided whether the export guard was live. *Source:* S3 A-108 / #137 (19 Nov).
24. Before editing a long-lived PR branch, merge origin/main into it. *Why:* stale branches cause conflicts and review churn. *Source:* Sprint 1.
25. Every "CI builds X" or "CI runs Y" claim is checked in the workflow file and the run log. *Why:* CI built only the devkit config while the v1 config was assumed covered. *Source:* S3 17 Nov (Theo, Kai, #116).
26. Conditional build dependencies must be proven by a compile of the exact build config in CI. *Why:* a config-conditional REQUIRES was silently dropped; only CI's compile found it. *Source:* 19 Nov evening (firmware upload build).
27. Check that test wrappers run every test they claim to run (globs, lint and typecheck coverage). *Why:* a wrapper ran 31 of 68 tests and still looked green. *Source:* S3 #121 (17 Nov); S3 CI additions #120.
28. Keep the slow mutation run out of short slices: gate it on a narrower path set, add it to the Final status needs in the same commit, and never run two test suites in one worktree. *Why:* an unlisted job can fail while the summary stays green, and a 15-minute run inside a 5-minute slice blows the time box and corrupts shared state. *Source:* S3 #138 (19 Nov, Kai); 18 Nov lesson (Sana, Lead).

### Testing and evidence
29. Derive numeric test expectations from the contract (interval x window), and check them in review. *Why:* a hand-counted expectation was wrong by a factor of four. *Source:* Sprint 1, PR #18.
30. Mutate the real caller path, and mutate the UI layer when a field is only used there. *Why:* tests of the unit alone leave the caller unguarded. *Source:* S3 17 Nov (Ines, #117); S3 #139 (19 Nov).
31. Cited doc paths and optional-dependency checks need a test. Never catch an exception and skip silently. *Why:* a skipped check looks like a pass. *Source:* S3 18 Nov lessons (Theo, Mira).
32. Verify RLS with the non-privileged role; admin setup and migrations run as the superuser. *Why:* the wrong role gives false passes or false failures. *Source:* Sprint 1 (details in PROJECT LESSONS).
33. If a build, test or hardware run could not happen, write "not run" and the reason in the review. Never imply it passed. *Why:* honest evidence is a hard rule (TEAM.md §5). *Source:* Sprint 1; S3 #122 and #128 ("compiled, never run on hardware").

### Reviews, decisions and public text
34. Large design PRs list conditions as numbered items (C1..Cn) with owner and line reference, so each can be closed. *Why:* loose comments are not tracked to closure. *Source:* Sprint 1, PR #13.
35. Each decision needed from Arsany goes to Needs Arsany with an A-ID, a needed-by date and your recommendation; items due within 24 h are pushed to Arsany at once, and overdue items are escalated the same day, not re-asked (TEAM.md §9). *Why:* A-094 and A-109 were overdue for two days with no recommendation to act on. *Source:* 17-19 Nov Needs-you lists.
36. Public text (posts, captions, alt text, showcase, website, release notes) has no PR numbers, task IDs, decision IDs, gate IDs, file paths or first names of real people (role names by default; PR & Social rule 4); run a repo-wide grep when a term changes, and check release bodies after publishing. *Why:* internal IDs leak into public copy; the v1.0.0 release body named gate IDs, A-IDs and PR numbers. *Source:* S3 #135 (18 Nov); S3 #137/#140 (19 Nov); S5 PR #290 and the v1.0.0 release body (3 Dec).
37. Use CI run numbers and measured counts in any claim, not counts copied from PR bodies. *Why:* PR bodies go stale (67+62 vs 66+61). *Source:* S3 19 Nov (Poppy).
38. Keep fiction or story material visually apart from facts, and date every "not built yet" claim. *Why:* readers take a story statement as a product fact. *Source:* 19 Nov evening lesson (cross-role, Lead).
39. **Pin every value that a bench or CI job reads to the contract, and grep for the old value when it changes.** When a pinned value changes (advertised UUID, timing constant, limit), grep `.github/` and `docs/` for the old value and list each copy in the PR.
    *Why:* the advertised BLE service UUID did not match the contract and was the first "no sensor found" cause; a changed timing constant left old values in bench docs.
    *Source:* S4 report 25 Nov (root cause 1, #212); S4 report 24 Nov lesson.
40. **Approve a feature that needs a deployed function only with its deploy route named in the review.** Name the route, its owner and the approval ID (A-152 in S4).
    *Why:* the api-keys and analytics functions were merged but not live on 27 Nov, which blocked 4.B2d, 4.B4b, 4.A8 and 5.6.
    *Source:* S4 report 27 Nov (A-146, A-152).
41. Approve work with deferred gaps only with a Status line in the file, a backlog row for each gap, every result cell filled (PASS, FAIL, NOT RUN or BLOCKED), and the approved scope named in one line (for example: v1 draft of the file, not a bench result). Approval never makes a task Done (TEAM.md §4): the row stays In review until every gap row closes. An approval with NOT RUN cells is never a QA pass.
    *Why:* a blank cell reads as a pass on a bench sheet, and a status line that disagrees with the table hides which gap is still open.
    *Source:* S5 PR #279 (30 Nov: 10 blank result cells, C5; 2 Dec: QA found row 18 NOT RUN where the status line said BLOCKED; QA check on the 2 Dec draft approval).
42. After agreeing a status string or an ADR addendum, grep every mention of it in all touched files, and check an addendum against main before approving it.
    *Why:* the agreed F-01 wording reached the checklist only after two architect rounds, each review found lines that the previous fix had missed.
    *Source:* S5 PR #284 (2 Dec, verdicts at 20:39 and 20:48 UTC); S5 PR #287 (ADR-004 addendum checked against commit a071978 on main, matches).
43. Check the body each sender produces against the receiver's validator in the same review. *Why:* #301 and #303 disagreed on ts and envelope, and each PR looked fine alone. *Source:* 5 Dec architecture reviews (#301, #303).
44. Name the contract each new device posts to before drafting its data flow. *Why:* the per-sensor gap surfaced only at the data-flow step. *Source:* ADR-019 (5 Dec 2026).
45. Check the ADR number and filename against docs/adr before writing. *Why:* ADR-009 already existed, so the new ADR became 019. *Source:* ADR-019 (5 Dec 2026).
46. Route stale text to its owner, do not leave it. *Why:* ADR-019 still said custom PCB is V2.1 after A-197. *Source:* ADR-019a review (5 Dec 2026).
47. Read an ADR's status and body from origin/main, not from the brief or the branch. *Why:* a brief can describe an ADR that has since changed; main is what the team reviews against. *Source:* ADR-019a review (5 Dec 2026): `git fetch origin main` showed the same Accepted text as the branch, and the brief was checked against it.
48. When an ADR supersedes a body, grep README, runbooks and the QA plan for the old names in the same review, and list each hit. *Why:* the V2 body was still described in `cloud/README.md`, `cloud/DEPLOY-INGEST.md` and `qa/v2-demo-test-plan.md` after the ADR said it was replaced. *Source:* ADR-019a section 6 review (5 Dec 2026).
49. Check each cited decision ID (A-xxx) against the repo before citing it; mark it "not in repo" if it is absent. *Why:* an ID that exists only in chat cannot be traced by the next reader. *Source:* ADR-019a decision options note (5 Dec 2026): A-193, A-196 and A-199 found in `V2.md` and `team/reports/2026-12-05.md`.

## Adopted from the Drive skills (5 Dec 2026)
- Every design claim carries its basis: sourced, measured, simulated or assumed. Assumptions are listed, not hidden.
