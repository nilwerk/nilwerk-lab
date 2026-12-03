# Claim-check, content pack 3 Dec 2026

For reviewers only. IDs, commit SHAs, run numbers and file paths live here and nowhere in the post text. Checked 3 Dec 2026, 07:50 Berlin; re-read on the posting day.

| # | Claim (where used) | Type | Source (exact) | As of |
|---|---|---|---|---|
| 1 | Upload and device-claim connections pin one root (GTS Root R4); full bundle not used there (all three texts) | measured (code, offline) | `projects/plant-monitor/qa/security-checklist.md` row T-02; `firmware/components/upload/src/nw_upload_idf.c` (include and certificate line); `firmware/components/provisioning/src/nw_prov_idf.c:78`; pin commit a071978 (28 Nov) on main | 2 Dec 2026 |
| 2 | Pin checked offline only; compile runs in CI (LinkedIn EN/DE engineers block) | measured | security checklist, F-01 and T-02 rows: "Not compiled here (first ESP-IDF compile is CI)" | 2 Dec 2026 |
| 3 | F-01 "closed in code" (LinkedIn EN/DE layer 1: "owner has confirmed this gap is closed in code") | decision | owner decision A-181 (1), Needs Arsany tab, 2 Dec 2026; ADR-004 addendum (PR #287, merged 2 Dec 2026, owner decision cited) | 2 Dec 2026 |
| 4 | OTA download still uses the bundle; accepted for v1 only, fix in v2 | measured + decision | security checklist F-01 and v2 backlog; `firmware/sdkconfig.defaults:6` (bundle enabled); owner decision A-179 (1 Dec) scoped to OTA by A-181 (1) | 2 Dec 2026 |
| 5 | Live chain check not run; v1 gate, read-only on release build (all three texts) | measured (Not run) + decision | security checklist F-08 row; commit a630170 "NOT RUN (no ingest host in repo)"; owner decision A-181 (2), 2 Dec 2026; Plan row 5.11 | 2 Dec 2026 |
| 6 | Re-check: 44 pass, 2 fail, 15 not run (engineers blocks) | measured | `projects/plant-monitor/qa/security-checklist.md` status line (line 152); PR #284 body | 2 Dec 2026 |
| 7 | Tag v1.0.0 on main (all three texts) | measured | `git tag` v1.0.0 points to cf8b7bc; `git merge-base --is-ancestor cf8b7bc origin/main` succeeds | 3 Dec 2026, 07:50 |
| 8 | GitHub release v1.0.0 published, no files attached | measured | `gh api repos/nilwerk/nilwerk-lab/releases/tags/v1.0.0`: assets list empty; release published 2 Dec 2026 21:50 UTC | 3 Dec 2026 |
| 9 | Release job that attaches files failed on 2 Dec (not presented as success) | measured | GitHub Actions run 46978652745 (workflow "release", branch v1.0.0), job "Attach files to the release", step "Assemble the release files", conclusion failure; log: "zip error: Could not create output file", "Process completed with exit code 15" | 2 Dec 2026, 22:07 UTC |
| 10 | Quality gates G5 and G6 "Pass with waivers" (engineers blocks) | decision | `team/reports/2026-12-02.md`, update section (A-180 option a). Note: the Quality Gates tab in the sheet was not read for this pack; the claim rests on the daily report | 2 Dec 2026 |
| 11 | G5 two waivers (A-178, A-179); G6 two waived (6.4, 6.5), one after close (6.7) | decision | `team/reports/2026-12-02.md`, update section | 2 Dec 2026 |
| 12 | Bench pass met by owner attestation on 1 Dec (all three texts) | decision | `team/reports/2026-12-02.md`, "Sprint S5" bullet ("Met by owner attestation on 1 Dec") | 2 Dec 2026 |
| 13 | "Prototype, not a product for sale" | brand rule | `showcase/brand/brand-kit.md` §6b.4 | - |
| 14 | "Code changes go through architect review and QA" (not "every change", per playbook rule 20) | process | `showcase/workflow/team-workflow.md`, "Who is on the team" and "One day" | - |
| 15 | "AI agents, led and reviewed by humans" line | brand rule | `showcase/brand/brand-kit.md` §5b.4 (DE line from the same section) | - |
| 16 | No new bench measurement in this post (LinkedIn DE/EN, Instagram) | statement about the post | this pack contains no bench figure; the only bench-related claim is #12 | 3 Dec 2026 |

## Open points for the reviewers
- **Release job failure (#8, #9):** the 2 Dec daily report does not mention it. The lead should confirm the state of the v1.0.0 release (re-run, re-tag or leave as is) before posting. The post says only what is true today.
- **Quality Gates tab (#10):** the sheet was not read for this pack. Confirm G5 and G6 there before posting.
- **Live chain check (#5):** the post says "not run yet". Re-read on the posting day; if it has run, update layer 1 and the engineers block.
- **Image:** none. No Instagram draft until a real capture exists. A real screenshot of the release page would show the missing files, which fits the honest story.
- **German:** a native speaker checks the German text and decides whether to translate the status words "Pass with waivers" and "Not run".
- **Technical check:** the architect checks #1 to #6 and #7 to #11 before approval.

## Public-text check (run before the PR)
- No PR numbers, task IDs, decision IDs (A-xxx), finding IDs (F-xx), file paths, commit SHAs or run numbers in `posts.md`: checked.
- No first names of people (the owner and the team are named by role): checked.
- No prices, offers, customer names, internal URLs or Needs Arsany content: checked.
- No superlatives ("first", "best", "fastest") and no "will" for unbuilt things: checked.
- No "every" about reviews without a verdict: checked.
- Human-equivalent hours do not appear in the public texts.
