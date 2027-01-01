# Release and recovery checks

This is a personal design exercise. The checks below apply to the [host simulation](README.md). They document no product release or external sign-off.

| Requirement | Counterexample to replay | Pass condition in [test_replay.c](tests/test_replay.c) |
| --- | --- | --- |
| Publish a complete pair | Interrupt after just the weights, or after both saves before verification | `clean` still selects 5/5 at both cuts. Only a verified candidate can change the choice |
| Reject incompatible assets | Mix either half with group 5 or supply two absent IDs | `old preprocessing`, `old weights` and `unknown pair` leave staging empty |
| Keep inventory separate | Start with record 6 and fail the destination check | `record ahead` retains the failure and confirms 5/5 on subsequent boots |
| Require current evidence | Return 5/5 or 6/5 after selecting 6/6 | `old pair reported` and `mixed report` withhold confirmation, then observe 5/5 twice |
| Preserve failures across repair | Replay an old session, miss an inventory save, then retry with a fresh report | `repair` ends at 6/6 with record 6 and both fault flags |
| Keep redelivery idempotent | Restart at every cut and repeat any existing offer | Selection follows the [state table](spec.md). Final stored fields match the control after two more boots |

## Decision after a run

1. Run [both builds](README.md#reproduce). Require the expected output, zero exit status and no sanitizer diagnostics. Stop on a changed verdict, missing case or lost fault.
2. For a rejected candidate, require a fresh report of 5/5 before declaring recovery. A stale report leaves the current boot unresolved. For an observed 6/6 with a stale record, retry bookkeeping after fresh confirmation and retain the failure.
3. Keep device release undecided. Target evidence for storage durability, reset behavior, independent identification of loaded assets, [job completion](../../08-psram-completion/README.md) and model output quality is outside this replay.
