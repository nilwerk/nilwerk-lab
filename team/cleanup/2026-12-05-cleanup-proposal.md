# Repo cleanup proposal, 5 Dec 2026 (corrected)

Status: PROPOSAL, nothing deleted. Per TEAM §14, agents propose and the owner decides.
Method: `git ls-files` inventory of 1,818 files; name patterns; reference search on main (path and basename, with and without extension).

## Correction to the first draft

The first draft (e2a0968) proposed removing folders that the docs depend on. A reference check shows none of the first-draft removals is safe. Those rows are withdrawn.

| Draft item | Why it stays |
|---|---|
| `mechanical/enclosure_v1_demo/` (called a duplicate) | It is the CadQuery source. `docs/v1-quickstart.md` and `docs/handover-index.md` tell people to run `build_v1.py` and `fit_check_v1.py` there. |
| `enclosure/v1_demo_fit5/` | Current round-3 exports. `docs/case-study-v1.md`, `docs/v1-quickstart.md` and `docs/handover-index.md` point at it. |
| `enclosure/v1_demo_compact/` | Round-2 exports. Its README and `mechanical/enclosure_v1_demo/README.md` say they stay as the record. Still referenced by `LESSONS.md`. |
| `enclosure/v3/*_assembly_tail{14,20}.step` | Listed in `enclosure/v3/README.md` ("Files", line 119). The draft's zero count came from matching the basename without the `.step` extension. |
| `cloud/DUPLICATE-4.B2.md` | Cited as evidence by `showcase/content/diary/claim-check.md`, `diary_data.py` (EN and DE text), and `showcase/content/company/calendar.md`. Removing it breaks the showcase. |

**Result: no file is safe to remove on this evidence.** The "duplicates" are round records and build sources that the team has kept on purpose.

## Check first (not decided)

| Path | Question for the owner |
|---|---|
| `skills/references/old-projects.md` | Is anything still using it? Read it before deciding. |
| `projects/plant-monitor/mechanical/jlc_prep/out/plant-monitor-board.step` (3.2 MB) | Does the JLC order cite this file? If not, it could move out of git. |
| `projects/plant-monitor/app/wireframes/00-full-page.png` (1.8 MB) | Still used by the app or the design docs? |
| `showcase/content/2026-11-17/video/` (soundtrack.wav 2.2 MB, rough-cut .mp4 0.9 MB) | Move to LFS or external storage (not a delete). |
| `skills/vendor/` (309 files) | Vendored skills. Check which ones `skills/ROLE-MAP.md` uses. |
| `showcase/` (about 600 files) | Dated content. Owner decides which folders are still needed. |

## Keep (checked)

- `.gitignore` already excludes build output (`build*`, `sdkconfig*`, `bench-artifacts/`, `build-hub-host/`).
- `team/`, `guidelines/`, `docs/`, `bench/`, `.github/workflows/`: in use.

## Next steps

1. Owner reviews the "Check first" list. Each decision is recorded here.
2. Any removal goes in its own PR, after the references in its row are fixed or confirmed unused, with the mechanical tests and CI run.
