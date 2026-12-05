# Repo cleanup proposal, 5 Dec 2026

Status: PROPOSAL. Nothing deleted. Per TEAM §14, agents propose cleanups and the owner decides.
Method: `git ls-files` inventory of 1,818 tracked files; name patterns (duplicate, old, backup); reference search with `git grep` on main (count = files that mention the path).

## A. Candidates to remove (duplicate or superseded, low reference count)

| Path | Files | Refs | Why | Action |
|---|---|---|---|---|
| `projects/plant-monitor/enclosure/v1_demo_compact/` | 12 | 10 | Same v1 demo assembly as `enclosure/v1_demo/`, compact variant | Confirm the compact variant is not the chosen one, then remove |
| `projects/plant-monitor/enclosure/v1_demo_fit5/` | 13 | 6 | Fit trial of the v1 demo | Remove if fit5 result is in a doc |
| `projects/plant-monitor/mechanical/enclosure_v1_demo/` | 8 | 6 | Second copy of the v1 demo (Python sources) next to `enclosure/v1_demo/` | Decide which copy is canonical, drop the other |
| `projects/plant-monitor/enclosure/v3/*_tail14.step`, `*_tail20.step` (4 files) | 4 | 0 | Unreferenced STEP trial variants, about 4.9 MB | Remove |
| `projects/plant-monitor/cloud/DUPLICATE-4.B2.md` | 1 | 7 | Comparison note from 8 Nov, status "for Arsany / Lead decision". Decision is old | Owner decides: keep as record or delete; if kept, move to `docs/adr/` or `team/learnings/` |

## B. Check first (not decided)

| Path | Why check |
|---|---|
| `skills/references/old-projects.md` | Name says old; read and decide |
| `projects/plant-monitor/mechanical/jlc_prep/out/plant-monitor-board.step` | 3.2 MB build output, but JLC order may cite it. Check before removing |
| `projects/plant-monitor/app/wireframes/00-full-page.png` | 1.8 MB image, check whether the app still uses it |
| `showcase/content/2026-11-17/video/soundtrack.wav`, `rough-cut_*.mp4` | 3.1 MB media in git. Consider Git LFS or external storage (not a delete) |
| `skills/vendor/` (309 files: kicad 129, datasheets 68, expo 29, spice 16, cadquery 14, emc 13, bom 11, lcsc 7, structural-analysis 5, kicad-tools 4) | Vendored third-party skills. Not reviewed file by file. Check which are used by ROLE-MAP |
| `showcase/` (about 600 files) | Marketing content. Not reviewed. Owner decides which dated folders are still needed |

## C. Keep (checked)

- `.gitignore` covers build output (`build*`, `sdkconfig*`, `bench-artifacts/`). No build output tracked.
- `team/`, `guidelines/`, `docs/`, `bench/`, `.github/workflows/` are in use (referenced by TEAM.md and the workflows).

## D. Next steps (proposed, not done)

1. Owner approves or rejects each row in A. Approved rows go in one PR, removed with `git rm`, and the tests and the CI check are run before merge.
2. Check the rows in B by name (Lead, with the owners of each area).
3. Keep this file as the record of the cleanup decision; add the result of each row.
