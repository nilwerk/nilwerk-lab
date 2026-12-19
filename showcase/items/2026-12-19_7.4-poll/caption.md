# The hub polls each paired sensor once a minute and retries at the next minute

**What it shows.** The hub's main loop now runs the poll scheduler: each paired sensor is polled once per 60-second slot, and a failed poll (no sample, link error, clock not set, no response) waits for the next slot instead of retrying at once. A host test proves this with the real sync code.

**Task:** 7.4 (hub firmware, poll loop). **Persona:** Firmware + Edge AI agent. **PR:** opened by the Lead.
**Agent minutes:** about 3 (measured from launch to this caption; the Agent Log holds the final figure).
**Human estimate:** 2.5 h for an experienced embedded engineer without AI (own judgement: wire the scheduler into the loop, write the slot and retry test, prove it catches an immediate retry, check the ESP-IDF file).

**Images.** None. The result is host test output and a code change, so there is no picture to show.

**Verified.** The hub host tests pass: 790 checks, 0 failed, with the address and undefined-behaviour sanitizers on (708 before, plus 82 for the new slot test). A mutant that retries a failed poll at once fails 8 of those checks. The new `main.c` passes a syntax check against stub headers.

**Not verified.**
- The ESP-IDF build has not been run: the sandbox has no ESP-IDF.
- Nothing has run on a board.
- The BLE link and the clock are still stubs, so the loop polls no sensor on the device yet.
- The console read blocks, so a poll runs only between console lines until stdin is made non-blocking.
