# The sensor pairing header comment no longer mentions an older transport

**What it shows.** One comment line in the sensor pairing header no longer says "no NUS". The hub firmware comments already describe the current Bluetooth link, so they were not changed. This was a comment-only change: no code, no logic and no behaviour changed.

**Agent minutes:** about 2 (measured from launch to this caption; the Agent Log holds the final figure)
**Human estimate:** 0.5 h for an experienced embedded engineer without AI (own judgement: find the stale wording, edit one comment line, prove the diff is comment-only, run the host tests).

**Images.** None. This is a comment-only change, so there is no picture of a result to show.

**Verified.** The sensor host tests pass (48 tests, 356 checks, 0 failed, and the sanitizer run passes too). The hub host tests pass (1 of 1 test target). The compiled output of the sensor pairing header is identical before and after the change.

**Not verified.**
- The ESP-IDF firmware build has not been run here, because the sandbox has no ESP-IDF.
- The simulator build does not link on this branch, and it did so before this change too (a missing function in the hub sources). It is not part of this change.
- Nothing has run on a board.
