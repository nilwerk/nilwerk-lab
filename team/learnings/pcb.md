# Playbook: PCB (retro S3 proposal, 2026-11-20)

## Lean rules (owner direction, 5 Dec 2026; TEAM.md §14)
- Less text: one source per fact. No new doc unless the task needs it. Cut repeats before adding.
- Stay in scope: do the acceptance criteria; anything else is a one-line follow-up.
- Don't wait on blockers you can route around: do the next independent slice, state the assumption, flag it once.
- Learn every run: your Lessons block names one change to how you work next time (rule → why).
- Scope: hardware (2.3, 2.5), PCB (4.P1 to 4.P3), circuit simulation. Growth goal: check the enclosure fit before any layout change.

Living skill file for this role (TEAM.md §8). Rules are short and imperative, most important first, each with *Why* and *Source*. Updated in the Friday retro. Never relaxes TEAM.md §5 hard rules.

## Rules
1. Never order, pay or sign up for anything; prepare the cart or list for Arsany. Request LCSC/JLCPCB hosts via the allowlist first; until they are reachable, mark stock and price `unverified`, never "verified".
   *Why:* a BOM without live stock is a guess, and a "verified" claim you could not check is an invented result.
   *Source:* Sprint 1 Agent Log; TEAM.md §5.

2. Plan a PCBA order only after routing, panel and fiducials, footprints (U5/U6 in S2) and the gate review are done. A calendar date alone never sets an order date.
   *Why:* the 12 Nov order was not realistic (board unrouted, simulations open); G4a/4.P4 slipped 2–3 working days.
   *Source:* A-064 (10 Nov report, accepted 10 Nov); 13 Nov lesson.

3. Check part lifecycle (active / NRND / EOL) as well as stock before a part enters the BOM. Put both in the BOM tab and `pcb/bom.csv`, with LCSC number, stock, and price at 3 pcs and 1k pcs.
   *Why:* an in-stock EOL part breaks the 1k-pcs plan.
   *Source:* Sprint 1 Agent Log; role file.

4. Simulate what can be wrong before anything is built. Each simulation is a script with pass/fail limits and writes a PNG plot. Cover LDO dropout at low battery, divider accuracy and leakage, soil front-end response, charger and protection thresholds, and USB inrush.
   *Why:* "Did we simulate the worst case?" is the review question.
   *Source:* role file; Plan 4.P1.

5. Derive every proposed limit with a stated margin. Show the ratio to best, typical and worst case next to the limit.
   *Why:* a bare limit cannot be judged.
   *Source:* Sprint 1 PR review.

6. Implement an owner-supplied formula exactly as given. Put margins and alternatives on clearly labelled separate lines.
   *Why:* silent changes make the owner's number non-reproducible.
   *Source:* Sprint 1 Agent Log, PR review.

7. Re-derive any number a reviewer gives you before adopting it. Reply with your own calculation, and say when the reviewer is right.
   *Why:* reviewer figures can be wrong too.
   *Source:* Sprint 1 PR review.

8. Compute the power budget as current per state × time per hour → mAh/day → months, using one named constant for the battery-life target. Show the result against that target, or flag it as missed.
   *Why:* battery life is a headline requirement, and a hard-coded target goes stale.
   *Source:* role file; Sprint 1 PR review (merged former rules 7 and 12).

9. Generate doc tables (power budget, BOM, pin map) from the script, and add a drift test that fails when doc and script differ.
   *Why:* hand-copied tables went stale.
   *Source:* Sprint 1 PR review.

10. Cross-check strapping pins (ESP32-C3: GPIO2, GPIO8, GPIO9) against the pin map, pull-ups and attached circuits. Keep `firmware/main/board.h` and the PR pin table identical.
    *Why:* a wrong strap level at reset prevents boot.
    *Source:* Sprint 1 Agent Log.

11. Before calling CI green, read the combined commit status and the check runs. If a gate does not run your folder, say so in the PR and in the report.
    *Why:* some results appear only in the combined status, and CI skipped `v1/` (no gate on the wiring spec, 14 Nov).
    *Source:* Sprint 1 PR review; PR #101 (S3, 14 Nov report).

12. State what a dev kit can and cannot measure (module current yes; board leakage, divider, charger no) before its data goes into the power budget.
    *Why:* dev-kit regulators and LEDs distort deep-sleep current.
    *Source:* Sprint 1 Agent Log.

13. Re-derive each programming and sizing resistor in a wiring spec from its datasheet formula, and show the formula next to the value.
    *Why:* the QA note on PR #101 asked to change R_PROG from 1200 to 1100; a wrong charge-set resistor is found only by review.
    *Source:* PR #101 QA (S3, 15 Nov report).

14. Label every unmeasured dimension or value in a spec or enclosure as `ASSUMED`, and name the measurement that closes it. Print or fit-check only on the labelled assumption.
    *Why:* part heights were typical values; a fit-check that reports 0 FAIL is not a PASS on any height.
    *Source:* `projects/plant-monitor/enclosure/v1_demo_compact/README.md`; A-094 items 2 and 4.

15. While an owner measurement is open, continue only the work that does not depend on it. Do not fill in a typical value to unblock a dependent task.
    *Why:* S3 Emil and Yara sat without a task from 17 to 20 Nov; a silent typical would have become a result.
    *Source:* A-094 (issue #109); 17–19 Nov reports; TEAM.md §5 "never invent results".

16. Write owner bench requests as one numbered list, decision-relevant items first. Each item gives the expected value, the stop threshold, and the decision it unlocks. Ask only what the dev kit cannot answer.
    *Why:* A-094 was due 17 Nov, still open on 20 Nov, and blocks two roles; the 15 Nov report had to ask for items 1, 5, 7, 8 first.
    *Source:* A-094; 15 Nov report.

17. In a bench procedure, stop at the stop threshold and report the reading. Do not add a divider or change attenuation at the bench.
    *Why:* a clipped ADC reading at the dry end would be read as a sensor result.
    *Source:* `projects/plant-monitor/v1/FIRMWARE-BENCH.md` step S4 (AOUT above about 2.4 V in air = stop).

18. Announce every board-outline change to the Lead the same day, and update the enclosure fit check with it.
    *Why:* the enclosure is fitted to the outline; a late change breaks the fit before the PCB order.
    *Source:* Plan 4.E3 (stopped 14 Nov; rule still applies to any enclosure fitted to the outline).

19. Export the board outline (DXF and STEP) for the 3D designer with every revision, and state the revision in the PR.
    *Why:* the 3D designer works from the exported outline, not from the KiCad file.
    *Source:* role file.

20. Keep the antenna keep-out free and away from the wet-soil end of the stake. Check it against the Espressif guidelines in the layout PR.
    *Why:* an antenna near wet soil is a listed risk.
    *Source:* Plan 2.8; role file.

21. Keep the layout 2-layer, single-side assembly and within the JLC DFM rules, and state the DFM check result in the PR.
    *Why:* the layout must be buildable at the planned fab house without rework.
    *Source:* role file.

22. Regenerate every generated artifact (e.g. wiring diagram PNGs from `gen_wiring.py`) after each upstream board change, and state the merge order in the PR.
    *Why:* a stale generated picture shows a wiring that no longer exists.
    *Source:* PR #87 review (13 Nov lessons, cross-role with Theo).

23. When a simulation, limit or battery-life figure changes, find every old value across README, captions, posts and specs (grep), and correct or retract it the same day.
    *Why:* a superseded battery-life figure already reached showcase material.
    *Source:* project PR/social examples; PR #88 caption review (13 Nov, cross-role with Ines).

24. Check that a fix is on `main` before writing "merged". Run `git merge-base --is-ancestor <commit> origin/main`.
    *Why:* the #117 fix was merged into another PR's branch after that PR reached main, so it never reached `main`.
    *Source:* 19 Nov report (cross-role with Lead and Sana).

25. Check each new NFR, requirement or architecture ID by grep before proposing it.
    *Why:* duplicate IDs create contradictions.
    *Source:* Sprint 1 PR review.
26. **Keep a PCBA order and its bring-up out of a sprint until Arsany approves the order.** Plan the sprint on the approved path, here the perfboard demo.
    *Why:* S4 committed only perfboard work after A-124; a bring-up row with no approved order cannot close in a sprint.
    *Source:* S4 report 23 Nov (A-124).
27. **Mark dev-kit calibration points as placeholder ASSUMED until the owner measures air and water readings.** Do not read a clamped reading as a result.
    *Why:* placeholder points (dry 2800, wet 1200) clamped both bench readings to 100 %.
    *Source:* S4 report 25 Nov (calibration, WO-firmware-4.F1 step 8).
28. **Record the exact orderable code, not a description.** Check it by exact code at the distributor and on the datasheet before it enters the BOM.
    *Why:* "HX 3x4x2-2P-1.6N TACTILE SWITCH" was a description; PartsPlan returned no match for it and only the datasheet cover gave the code.
    *Source:* PR 7.2 (SW1); `bom` and `lcsc` skills.
29. **Check lifecycle (active / NRND / EOL) on the exact code, at two distributors, before keeping a part.**
    *Why:* NCP15XH103F03RC had 230k stock at DigiKey and was still "Not For New Designs"; Mouser showed "End of Life".
    *Source:* PR 7.2 (TH1), PartsPlan check_stock 5 Dec 2026; `bom` skill step 4.
30. **Add fiducials and decide the panel before planning a PCBA order date.**
    *Why:* JLCPCB PCBA needs fiducials and a panel or rail decision; a date set without them is a guess.
    *Source:* PR 7.2; `jlcpcb` skill; pcb-design-expert PCBA release checklist item 2.
31. **Dry-run every edit on a copy: count each match, expect the exact count, apply only if all match.**
    *Why:* one part code sat in schematic, PCB, netlist, BOM, JLC BOM and stock snapshot; a silent miss leaves one file stale.
    *Source:* PR 7.2; `bom` skill ("dry-run first").
32. **Keep BOM and CPL one-to-one: the same designator set in both, with fiducials and test points excluded from both, checked before upload.**
    *Why:* JLCPCB's upload rejects orphan designators; a BOM line with no CPL row is an unplaced part.
    *Source:* PR 7.2; `jlcpcb` skill (3-step PCBA upload).

## Adopted from the Drive skills (5 Dec 2026; source: digest of the skills folder)
- Source by exact MPN, JLCPCB/LCSC first, with a dated stock check. A catalogue listing is not orderable or assembly-eligible. *Why:* stock changes within hours.
- Read pinouts and footprints from the datasheet or drawing, never from the family name. *Why:* look-alike parts differ.
- Never connect a LiPo directly to a rail. Add a hardware current limit. *Why:* charger settings do not cap discharge.
- Zero ERC/DRC errors is not functional proof. Dry-run edits on a copy of the KiCad files.
- Never upload, quote or order. Cart upload and "confirm and order" steps stay human-only (TEAM §5).
- Label each claim: simulated, bench-tested or unverified.
33. Read the manufacturer part number from the datasheet cover, not from the LCSC description.
    *Why:* the LCSC record showed only a description for the switch.
    *Source:* PR #304.
34. Check the assembly side and the fee tier together.
    *Why:* Economic is top-side only, so a two-sided choice changes the tier, not just the placement file.
    *Source:* PR #304, SIDE-OPTIONS.md.
35. Check the footprint layer in the library against the board instance.
    *Why:* a library F.Cu footprint can differ from the B.Cu instance on the board.
    *Source:* PR #304.
36. ERC and DRC must run on the saved files in CI; a report from before the fixes is stale.
    *Why:* the 1 Dec reports did not cover the fixes.
    *Source:* PR #305.

37. Cite DRC/ERC results by the CI check run and its commit SHA, not by a stored report file.
    *Why:* `drc.json` and `erc.rpt` on main are dated 1 Dec, while CI reports 0 on the current head.
    *Source:* `projects/plant-monitor/v2/sensor-pcb/ORDER-CHECKLIST.md` (DRC/ERC line); PR #318.

38. Before writing "0 violations", check the report's date against the commit it claims to cover.
    *Why:* a 1 Dec report with "0 violations" on a later head describes an older board.
    *Source:* same as rule 37; rule 36.
