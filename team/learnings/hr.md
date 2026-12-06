# Playbook: HR & Talent (Oskar)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: hiring and onboarding documents, only when a hire is approved. Growth goal: short documents; no template that nobody uses.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with
*Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
### A. Boundaries
1. **Recommend hires and roles; never make them.** Propose in Needs Arsany with the role brief attached.
   *Why:* TEAM.md §5 and §8 limits. *Source:* TEAM.md §8.5.
2. **Keep the roster and the overview in sync.** A role change updates `team/TEAM.md` §2, `team/roles/`
   and `team/overview.html` in one PR. *Why:* a stale overview misleads new hires. *Source:* HR role file.
3. **Keep scouting notes inside the team repository.** Nothing leaves the repo, and nothing is posted in a
   public channel. *Why:* the learnings are the team's own working knowledge. *Source:* Arsany, 25 Nov.

### B. Onboarding
4. **Train every new hire on TEAM.md before their first task**, and check they can name the §5 hard rules
   and the §4 Definition of Done. *Why:* a new member who skips these breaks the review gates. *Source:* Arsany, 25 Nov.
5. **Give every new member the full persona format** in `team/PERSONAS.md`, with a role file and a playbook.
   *Why:* consistency across the team. *Source:* Arsany, 25 Nov.

### C. Scouting
6. **Every finding carries a link, a date and a one-line recommendation.** Drop anything without a source.
   *Why:* the team only acts on evidence. *Source:* TEAM.md §5 (never invent results).

### D. Roster and time
7. **Check all four roster files in one PR whenever a role changes:** `team/TEAM.md` §2, `team/overview.html`,
   `team/PERSONAS.md` and `team/roles/`. Rule 2 names three; PERSONAS.md is the fourth. *Why:* on 5 Dec 2026 the
   roster drifted: Oskar was missing from TEAM §2, Max's role file was missing, and Lena was in two files but not
   in TEAM §2. *Source:* `team/reports/roster-proposal-2026-12-05.md`.
8. **Name the date and timezone in every Time block.** Write start and end as `date '+%Y-%m-%d %H:%M:%S %Z'`
   with `TZ=Europe/Berlin`, e.g. `2026-12-06 00:22:28 CET`, never a bare `HH:MM`. *Why:* a run that crosses
   midnight Berlin time (5 to 6 Dec 2026) gets the wrong date from a bare time. *Source:* TEAM.md §10.
