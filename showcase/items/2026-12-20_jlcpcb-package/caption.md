# One CI job now builds the JLCPCB package for the plant-monitor board

**What it shows.** The CI `pcb` job runs one export chain: ERC and DRC gates, then the Gerber, drill, CPL and panel export, then the JLCPCB zips, then an independent check of the zips. It uploads one artifact, `pcb-jlc`, which carries a NOT-FOR-ORDER marker because the board is not routed yet.

**Task:** Pipeline cleanup for the JLCPCB package (owner request, 20 Dec 2026: one export path, no partial steps). **Persona:** Pipeline / DevOps. **PR:** opened by the Lead.
**Agent minutes:** measured from the run start and end times in the report; the Agent Log holds the final figure.
**Human estimate:** 4 h for an experienced engineer without AI (own judgement: refactor the export script to take directories, wire the three steps into the job, write the verifier install, check the YAML, update the README).

**Images.** None. The result is a workflow change and a CI artifact list, so there is no picture to show.

**Verified.** The CI run and head SHA for the current PR head are in the PR #396 body (Evidence section), not repeated here, so this caption does not go stale on each push. Those are the only run IDs to trust for this PR.

**Not verified.**
- `kicad-cli` is not in the agent sandbox; the export ran only in CI.
- The JLCPCB uploader has not been opened, so the zip names are not checked against it.
- The board is not routed (117 unconnected items at all severities), so the package is not fab-ready and not for order.
