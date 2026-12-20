# Playbook: PR & Social (retro S3 proposal, 2026-11-20; S5 retro edits, 2026-12-04)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: showcase library, content drafts (drafts only), workflow definitions. Growth goal: evidence first; no public text with PR numbers, task IDs or first names.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
### A. Hard boundaries (drafts, approval, public text)

1. **Create drafts only, never publish or schedule.** Metricool: `createScheduledPost` with `draft: true` and `autoPublish: false`. Never send for review with `createScheduledPostForReview` (it emails reviewers). Arsany publishes.
   *Why:* TEAM.md §5 hard rule; Arsany is the only publisher.
   *Source:* TEAM.md §5; `roles/pr-social.md`; Metricool tool test 8 Nov.
2. **Give every new draft a Needs-Arsany row** (type *Post approval*) with the Metricool planner link, the layer order and the claim-check link.
   *Why:* approval is the only route to publishing.
   *Source:* `roles/pr-social.md`; A-109 (17–19 Nov).
3. **Do not post a slot whose approval is still open.** If the slot passes, leave it and say so; not posting is safe.
   *Why:* the first 12:30 slot on 18 Nov passed while A-109 was open; nothing went out.
   *Source:* daily reports 18 and 19 Nov, A-109.
4. **Public text carries no PR numbers, task IDs, decision IDs (A-0xx), gate IDs (G5), finding IDs (F-08), run numbers, commit SHAs, file paths or first names.** This covers post text, captions, alt text, image text, the German text, and release notes or release bodies. Keep those IDs in the claim-check only.
   *Why:* IDs mean nothing to a buyer and a first name is a real person's data; the public v1.0.0 release body carried gate IDs, A-IDs and PR numbers.
   *Source:* Theo on #135 (18 Nov); Theo on #137 and #140 (19 Nov); Theo on #290 findings 7 and 8, Ines grep of posts.md (3 Dec).
5. **Use role names for people in public text. Never use a first name.** Rule 4 applies to people too. The hardware tester stays "our hardware tester" until Arsany re-decides this in Needs Arsany.
   *Why:* the 19 Nov lesson is "no first names"; `roles/pr-social.md` line 48 still says "first name only with his OK", a conflict the Lead or Arsany must resolve there.
   *Source:* Theo on #135 and #137/#140 (19 Nov); brand kit §5c.3.
6. **Keep needs-Arsany and procurement content out of `showcase/`.** Needs-Arsany rows, decision IDs, prices, offers, lead-tracker data and order facts stay out of publishable folders. Hand them to the Lead as text in the result.
   *Why:* TEAM.md §13 and the public-text rule.
   *Source:* Theo's review of the Agent Diary PR (8 Nov); TEAM.md §13.
7. **Write no public statement about a real human that Arsany or the tester did not do on record.** No invented words, quotes, reactions, pronouns, feelings or private life. Use role names and "they". Label any persona speech as "persona voice", never as a verbatim log line.
   *Why:* hard rule from the owner; invented quotes were the mistake caught in the day-5 pack.
   *Source:* TEAM.md §5; Theo PR #48 (quote); Theo C6 and Ines QA on 17 Nov pack; owner direction 17 Nov.
8. **Public posts describe vision and progress in plain language; development status never blocks the story.** Say where the product is going and what the team has done. Keep the honest status in the "For engineers" block and the claim-check.
   *Why:* the owner wants confident, forward-looking posts; a status list reads as a dead end to a public audience.
   *Source:* Arsany via Nora, 20 Dec 2026 (content pack course correction); `showcase/content/2026-12-20/posts.md`.

### B. Evidence and claim-checks

9. **Build a claim-check row before the text.** Every number, date, name and status gets a row: claim, type (measured / calculated / simulated / estimated / decision), source (CI run, QA comment id, file, Agent Log date), as-of time. No row, no sentence. Cite the exact comment or run that says the thing; a neighbouring one can carry the wrong verdict.
   *Why:* unsourced sentences are caught late; the check-first order caught most S3 corrections; a wrong neighbour cites the wrong verdict.
   *Source:* brand kit §6b; PR #33 reviews; #131 C1–C8; Theo's review of PR #40.
10. **Take numbers from the CI run or the QA comment, never from a PR body or a doc.** Cite the run number or comment id. When sources differ, the measured run wins and the difference is noted in the claim-check.
    *Why:* PR body and docs said 67 + 62 mutants; the CI run said 66 + 61 (0 survived).
    *Source:* 19 Nov report, #138 CI run 7002274114; Poppy 19 Nov claim-check S1.
11. **Say "merged", "on main" or "live" only after `git merge-base --is-ancestor <sha> origin/main` succeeds.** A PR's branch can absorb a fix that never reaches main. Read public facts with `git show origin/main:<path>`, not from a local branch that may be ahead.
    *Why:* #117 went into the #114 branch after #114 landed, so it never reached main; the same happened to the 4.B2c path guard (#134); a local copy can carry edits that are not merged.
    *Source:* 19 Nov report (Lead lesson); `git show origin/main:` check, 5 Dec 2026.
12. **A release is not evidence of files. Check the release's assets list and its workflow run before writing "released with files" or "downloadable".**
    *Check:* `gh api repos/nilwerk/nilwerk-lab/releases/tags/<tag> --jq '.assets | length'` must print a number above 0 before any "with files" wording.
    *Why:* v1.0.0 showed 0 assets, and the job that attached them had failed on 2 Dec.
    *Source:* PR #290 Theo finding 8 and Ines check (e); CI run 46978652745; 3 Dec report lesson.
13. **Check the PR state before any fix round.** If the PR already merged, the fix goes into a new PR, and the post text says which version is live.
    *Why:* #127 merged before Poppy's fixes went in, so the fixes missed main.
    *Source:* 19 Nov report.
14. **Date every state claim and recount on the day of posting.** "Not built", "not run", "open", "on main" and every count carry an "as of <date, time Berlin>" label, and are re-read against current main and CI before a post is approved. Use "snapshot" for any card with an as-of time, quote the rounded value with its exact one, never reuse an old simulated figure once a newer calculation exists, and grep for "PR open" / "PR offen" before a post.
    *Why:* CI status and counts move within a day; "not built for the target" went stale after #120, and stale claims are the most common S3 correction; "PR open" went out as of 8 Nov in the Agent Diary.
    *Source:* Theo C4/C8 on PR #127; PR #40; 18 Nov as-of fix (8990e82); 19 Nov lesson; grep of `showcase/content/diary/posts.md`, 5 Dec 2026.
15. **Before writing "not compiled", "not built" or "not run", search the CI jobs on the head and on the release tag, and cite the run.**
    *Check:* `gh api repos/nilwerk/nilwerk-lab/actions/runs/<run>/jobs --jq '.jobs[] | "\(.name) \(.conclusion)"'` on the head run and the tag run; a success on the build job means "not compiled" is wrong.
    *Why:* a checklist said "not compiled here" while the firmware build had passed on cf8b7bc.
    *Source:* PR #290 Ines finding 2 (run 46978652745, job "Firmware (v1 image)", success); 3 Dec report lesson.
16. **Label every future feature "planned", never "built" or "live".** Vision posts may describe what the product will do, but each such line carries the word "planned" or "next", and no feature is shown as working until a deploy or test artifact exists.
    *Why:* a confident vision post must never read as a shipped feature; readers take unlabelled future tense as fact.
    *Source:* brand kit §5 and §6b.2; `roles/pr-social.md`; Arsany via Nora, 20 Dec 2026.
17. **When sources conflict, the latest primary source wins, and the conflict goes in the claim-check.** Gate and waiver claims: check the Quality Gates tab and the latest Needs Arsany answer, not the morning report. Build and test numbers: the latest CI run or QA comment. Cite the row or comment that says the thing.
    *Why:* the 2 Dec report called the live TLS check a v1 gate, while the gate tab waived it under A-182; the 3 Dec draft followed the morning state and QA found it contradicted.
    *Source:* PR #290 Theo (blocking 2, item 5) and Ines finding 1 (3 Dec); Ines on #121; 19 Nov claim-check; 3 Dec report lesson.
18. **No hardware claims before a real test.** Never write "works on a board", "tested on hardware", "flashed" or "measured on the device" until a bench artifact exists. Say "nothing has run on a board yet" where the reader would otherwise assume it.
    *Why:* no bench run has passed yet; a hardware word in a post is the most costly error we can make.
    *Source:* TEAM.md §5 ("never invent results"); brand kit §6b.3; S4 bench status (27 Nov report).
19. **Write what is not verified in the caption itself**, not in a comment: "not run on hardware", "tests on a PC only", "no board, no real Bluetooth handshake".
    *Why:* readers see the caveat only where they read the claim.
    *Source:* brand kit §6b.3; 18 Nov C22 caption.
20. **Check every region claim.** List non-EU helper services and say whether each is a decision or live.
    *Why:* "in the EU" is half the story when an AI service runs elsewhere.
    *Source:* Theo's review of PR #40.
21. **Never write "every" or "each" about reviews without a verdict per PR.** Say "every code change" and state what happens to docs.
    *Why:* report and docs PRs have no architect verdict.
    *Source:* Theo's review of PR #40.
22. **No superlatives or "will" without proof.** Avoid "first", "best", "fastest", "X times faster", "autonomous", "guaranteed", and "will" for anything not yet built.
    *Why:* UWG §5 and brand kit §5 words to avoid.
    *Source:* brand kit §5 and §6b.2; `roles/pr-social.md`.
23. **Time numbers come in two labelled kinds.** Agent minutes are measured: quote them from the Agent Log or the harness, and say what is excluded. Human-equivalent hours are always "about N h (estimated)", never a ratio like "X times faster".
    *Why:* avoids a false speed claim; the agents' own clocks read short.
    *Source:* TEAM.md §10; 19 Nov report note.
24. **No company names in our posts, and no references to other companies beyond the brand kit's rules.** A study of another company informs tone and structure only; it is never named in a post.
    *Why:* a comparison or a mention reads as an endorsement or a claim about someone else; the public text is about us.
    *Source:* Arsany via Nora, 20 Dec 2026; `roles/pr-social.md` (no logos of other companies, rule 49).
25. **Check canon facts against the daily reports before reuse.** The origin story comes only from `showcase/stories/origin/README.md`.
    *Why:* one canon keeps posts consistent; canon and reports can differ.
    *Source:* origin pack 5 Nov; Theo PR #40.
26. **Label simulated numbers as "simulated" until a bench test exists.**
    *Why:* the v2 battery figure is a power simulation.
    *Source:* origin pack 5 Nov.

### C. Voice, structure and the two layers

27. **Write every post in two layers.** Layer 1 is the plain story and leads. Layer 2 is a marked "For engineers" block (DE: "Für Ingenieure:") with the numbers, method, sources and caveats. Sources and caveats are never hidden.
    *Why:* two audiences; brand kit §5b.
    *Source:* brand kit §5b; owner request 7 Nov.
28. **Lead with the artefact, then the number, then the process.** One finished thing per post, not a list of everything.
    *Why:* a render or a green pipeline is believable at a glance; process talk is not.
    *Source:* `roles/pr-social.md`; TEAM.md §7.
29. **Show the human review step in every "how we work" post** (architect, QA, pipeline, Arsany merges), and end with "AI agents, led and reviewed by humans" (DE: "KI-Agenten, geleitet und geprüft von Menschen").
    *Why:* buyers want quality, not only speed; the line is the one wording used everywhere.
    *Source:* Theo's review of PR #33; brand kit §5b.4.
30. **Pick one post per day by the visual score.** Score the day's merged work (real screenshots, photo or 3D render, diagram, plot, number card, real-world hook; hardware photo or clip scores highest). Tie-break on the newest and most complete work, never the same agent two days running, fiction at most once a week, one line of rationale in `showcase/content/company/calendar.md`.
    *Why:* Arsany wants one strong, lively post a day.
    *Source:* chat 8 Nov (binding); `showcase/content/DAILY.md` §5.
31. **Write German in plain, correct German.** A native speaker (Theo or Nora) checks every German text before Arsany sees it. Use "Sie" in company posts.
    *Check:* no runnable check. The named native speaker's sign-off is recorded in the claim-check before Arsany sees the text.
    *Why:* correctness; German runs longer and breaks layouts.
    *Source:* brand kit §5; 17 Nov German checks.
32. **Use the approved v0.1 brand tokens and templates for every visual.** Run `showcase/brand/CHECKS.md` and the contrast check before committing.
    *Why:* the first carousel drifted from the website look.
    *Source:* PR #33; brand kit §1–3.
33. **Keep the team workflow definition in sync with TEAM.md.** Refresh `showcase/workflow/` after each retro. Before the PR, grep the whole repo for any term you renamed, including public text, captions and alt text.
    *Check:* `git grep -n '<old term>' -- .` prints no hits for each renamed term.
    *Why:* a renamed term left in one file contradicts the rest.
    *Source:* Theo on #135 (18 Nov); `roles/pr-social.md`.

### D. Fiction layer (AI crew series, Agent Diary)

34. **Fiction never contains a fact.** No number, result, date, customer, price, status word or "never/always/every" inside a dashed element. Grep every dashed bubble for digits and claim words after writing.
    *Check:* `grep -nE '[0-9]|\b(never|always|every)\b' <dashed-bubble-text-file>` prints no hits.
    *Why:* a funny story must never be mistaken for a result (UWG §5).
    *Source:* Theo C6 (17 Nov pack); Ines QA; brand kit §5c.2.
35. **Facts live only in solid green REAL boxes with a source line.** Dashed = imagined by Poppy; solid green = real, with date and review or test id.
    *Why:* readers must see at a glance which part is real.
    *Source:* brand kit §5c table; `showcase/content/2026-11-17/`.
36. **Every fiction post carries the chip and the honesty line.** The chip reads "FICTIONAL CREW LIFE · REAL ENGINEERING"; the line reads "AI crew, led and reviewed by humans" (DE: "KI-Agenten, geleitet und geprüft von Menschen").
    *Why:* the fiction must never pass for the record.
    *Source:* brand kit §5c.1; A-109 style approval.
37. **A virtual-office story is fiction.** Dark theme, dashed "FICTION · IMAGINED BY OUR AGENTS · NOT A REAL EVENT" banner, the same words in its first line, no real number, result, person, customer or quote.
    *Why:* funny stories must not look like results.
    *Source:* Agent Diary concept.
38. **Tell a real funny event as true, with its source.** Only imagined stories get the fiction label.
    *Why:* readers trust a team that laughs at its real stumbles.
    *Source:* Agent Diary week 2 plan; 17 Nov.
39. **Build the story from review comments and CI results, not from PR titles.** Pick five events with comment or run ids; the numbers come from those comments.
    *Why:* the best episodes and exact numbers were in the architect and QA comments.
    *Source:* 17 Nov episode build (PR-2026-11-17).
40. **Every achievement card has a source row** (PR comment id or CI run, as-of date) in that day's `claim-check.md`. No source, no card. IDs stay in the claim-check, not on the image.
    *Why:* the persona voice is lively; the facts stay exact.
    *Source:* Agent Diary concept; brand rule "no PR numbers on images".
41. **Real-world visuals are real or labelled.** Real screenshots and photos (with the integrator's OK) are shown as real. Drawings say "ILLUSTRATION, NOT A PHOTO". A progress tracker uses only real counts with an as-of time.
    *Why:* connecting to the real world must not produce a mock-up that looks like a result.
    *Source:* Agent Diary concept; brand kit §7.

### E. Visuals, accessibility, labelling and legal

42. **Mark AI imagery.** Any image, video or voice made by an AI model gets the platform's AI flag (Instagram `isAiGenerated: true`, LinkedIn label where offered) and an "AI-generated" line in the caption. Code-generated renders, plots and screenshots are not AI imagery, but the caption names their source.
    *Why:* EU AI Act Art. 50 and platform rules; honest labelling.
    *Source:* `roles/pr-social.md`; brand kit §7; team persona row.
43. **Never use `team/avatars/integrator.svg` in public images.** Every human uses `team/avatars/human-public.svg`; agent avatars use their own SVG.
    *Why:* the integrator avatar carries initials.
    *Source:* overflow check of the company carousel, 8 Nov.
44. **Give every agent avatar in a generated card a unique SVG id per use.** A duplicate id breaks the clip path.
    *Why:* squared corners at small size.
    *Source:* company carousel render, 8 Nov. (Code detail: see PROJECT LESSONS.)
45. **Look at every rendered PNG after each layout change, including the German version.** German runs longer, so check it separately.
    *Why:* overlaps showed only in German; the first render overflowed into the footer.
    *Source:* origin story build 7 Nov; 17 Nov render.
46. **Keep text at least 20 px on a 1080 px image, and check contrast on every tint.** On `warn-soft` use `--warntext`, not `warn` (4.2:1).
    *Why:* small mono chips fail AA first.
    *Source:* brand kit §5c.8; contrast calculation 17 Nov.
47. **Write alt text in both languages for every image.** Alt text describes both the comic and the green box.
    *Why:* accessibility; 17 Nov pack lacked German alt text.
    *Source:* brand kit §5c.8; `40345b2` (17 Nov fix).
48. **Check advertising labelling, alt text and the Impressum link before approval.** Legal points go to a professional, never answered as advice.
    *Why:* UWG §5 and media-authority guidance apply to company posts.
    *Source:* `showcase/learning/pr-skills-plan.md`; `roles/pr-social.md` (no legal advice).
49. **Use only own visuals and text.** No stock photos, other companies' logos, unlicensed music or song lyrics.
    *Why:* copyright.
    *Source:* `roles/pr-social.md`.
50. **Send no audio or text to an outside voice or AI service without Arsany's approval.** Produce frames, synthesised effects and burned-in captions, and write the voice-over as a script with timings. Never clone a real voice.
    *Why:* nothing goes to an outside service without approval.
    *Source:* 17 Nov environment check; brand kit §5c.7.
51. **Public media must be a URL Metricool can read.** Before promising an Instagram draft, check the media path; if it is not reachable, give Arsany the file names and caption instead of a text-only draft.
    *Why:* a text-only Instagram draft is rejected (INSTAGRAM:MISSING_MEDIA); the repo is private and third-party public hosts are forbidden.
    *Source:* Metricool tool test 8 Nov.
52. **Use `anthropic-skills:social` for structure only.** Never use the `raazmor-*` skills for Nilwerk.
    *Why:* generic structure; the other brand's context does not belong here.
    *Source:* checked 7 Nov.
53. **Link nilwerk.de and tag @nilwerk on Instagram and LinkedIn.**
    *Why:* new domain and handles.
    *Source:* chat 5 Nov.

### F. Working method

54. **Run the claim-check and the public-text check before asking Theo for review.** Theo checks the technical statements; Nora or a native speaker checks German; Arsany approves and publishes.
    *Why:* the reviews in S3 found the same classes of error (IDs in public text, stale numbers, unlabelled claims) each time.
    *Source:* #131 (C1–C8), #135 (corrections 1–7), 19 Nov fix round.
55. **Read the day's review comments before writing a post.** Pick the events from the comments and the CI run, then write the post.
    *Why:* that is where the facts with numbers are.
    *Source:* 17 Nov episode build (PR-2026-11-17).
56. **A post is Done only when:** draft exists (Content Plan row, Metricool draft link, evidence links), the claim-check is ticked, Theo has checked the technical statements, the German text is checked, and Arsany has approved or edited it.
    *Why:* the role's Done definition; drafts are not published.
    *Source:* `roles/pr-social.md` (Done means); brand kit §6b.5.
57. **Write "merged, not deployed" or "merged, not on the bench" for every feature without a deploy or bench artifact.** Never write "live" or "works on hardware" for those.
    *Why:* S4 merged 11 items with none Done, and the premium dashboard was merged but not deployed.
    *Source:* S4 report 27 Nov (A-131, A-146).
58. **Report bench progress by step, dated, and never as a whole-device claim while a step fails.** Example: "steps 1 and 2 pass; step 3 open (as of 25 Nov)."
    *Why:* the S4 bench passed sign-in and add-sensor, but the first reading never reached the screen.
    *Source:* S4 reports 23 and 27 Nov (bench status).
59. **Cite the full repo path in every claim-check row.** A short path such as `cloud/DUPLICATE-4.B2.md` does not resolve from the repo root when the file sits under a project folder; write `projects/plant-monitor/cloud/DUPLICATE-4.B2.md`. Check each path with `ls` or `git ls-files` before the row is ticked.
    *Why:* a reader who follows a short path finds nothing and cannot check the claim.
    *Source:* claim-check rows 18 and 35, `diary_data.py` and `company/calendar.md` row 14 fixed 5 Dec 2026 (path check).
60. **Study references for tone and structure, never copy them.** Reviewing how established brands present themselves (advertising, product showcase, team, community, posting rhythm) is allowed. Copy no text, images, colours or branding, and name no reference company in a post. Record only the idea taken, in the draft's plan notes.
    *Why:* good tone and structure travel; wording, look and brand do not, and copying them is a claim-and-IP risk (UWG §5, copyright).
    *Source:* Arsany via Nora, 20 Dec 2026 (reference review); rule 49 (own visuals and text only).
