# Update recovery contract

**Requirement.** After any modeled interruption, select either the previous complete pair or the verified candidate. A download receipt, an inventory entry and a successful startup report answer three different questions.

## Failure and change

In [07](../../07-model-bundle/README.md), a version saved before installation can say 6 when the copy fails. Using that record as a selector would choose missing data. Replacing the live weights first would create a second problem. A reset between component writes could expose weights 6 with preprocessing 5.

The [replay](replay.c) keeps 5/5 intact and stages both new components separately. One selection decision makes the whole candidate visible. This costs space for the previous pair and the candidate at the same time. The example stores group identifiers only, so its C structure size cannot estimate that cost.

## State transitions

One run covers one offer for a fixed graph. Pairs are written as weights/preprocessing. Only 6/6 is an eligible replacement for 5/5. Zero means absent. The two IDs stand for a compatibility contract established outside the replay. Matching labels cannot detect incorrectly labeled data.

| Stored phase | What survives a restart | Next selection | Event to advance |
| --- | --- | --- | --- |
| `EMPTY` | Previous pair and inventory | 5/5 | Accept one complete download |
| `DOWNLOADED` | Offered pair | 5/5 | Check both IDs, then stage weights or reject |
| `WEIGHTS_ONLY` | 6/empty in staging | 5/5 | Stage preprocessing |
| `PAIRED` | Both components in staging | 5/5 | Require a positive destination verdict and exact 6/6 readback |
| `SELECTED` | Verified pair selected for startup | 6/6 | Check a report for this boot before updating inventory |
| `REJECTED` | Failed attempt and reasons | 5/5 | Stop this attempt |

Identical redelivery leaves all fields alone, including after rejection. A different offer is refused while this attempt exists. A fresh attempt and reclamation of the previous pair are outside the exercise.

## Selection and observation

The harness supplies a unique session per boot and a report derived independently of inventory. Each session identifies one boot within this single attempt. Selection stays fixed between startup and observation. An interrupted boot can end before any report.

| Observation | Return value | Durable effect |
| --- | --- | --- |
| Session differs, even if the IDs match | `UNKNOWN` | Add `STALE_REPORT` and keep the selection pending a fresh observation |
| Current report disagrees with the selection | `UNCONFIRMED` | Add `WRONG_PAIR` and reject. The next boot selects 5/5 |
| Current report agrees with the previous selection of 5/5 | `FALLBACK` | Leave the attempt and inventory unchanged |
| Current report agrees with selected 6/6, inventory update fails | `RECORD_STALE` | Add `SAVE_MISSED` and retain 6/6 with the old record |
| Current report agrees with selected 6/6, inventory matches or is repaired | `ACTIVE` | Record 6 if needed. Keep prior faults |

A failed compatibility check adds `INCOMPATIBLE`. A failed destination check adds `COPY_FAILED`. Both reject the candidate. The flags retain fault classes for the attempt. They carry neither order nor frequency. A later boot always needs fresh evidence, even after `ACTIVE`. A disagreement cannot undo what already ran. Recovery itself needs a new 5/5 report.

## Interruption model

Each changing call to `deliver`, `advance` or `observe` represents one logical save of the resulting fields. A cut sees the entire previous state or the entire next state. The harness retains only `struct store`, the immutable previous pair and the fixed target. Session numbers and inputs come from the test. The harness supplies the remaining events after a cut. A missed inventory save assumes the fault flag can still be recorded.

The [cut sweep](tests/test_replay.c) checks the expected selection at every step, compares all stored fields with an uninterrupted run and checks two further simulated boot observations. The model excludes torn records, lost diagnostics, corruption after selection and simultaneous writers. It neither implements persistent storage nor verifies hardware behavior. See the [release checklist](release-checklist.md) for the boundary of the result and [run instructions](README.md) for exact output.
