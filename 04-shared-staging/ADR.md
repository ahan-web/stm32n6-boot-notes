# One installer for two receivers

## Context

In the reviewed STM32N6 path, USB reception in the second-stage bootloader (SSBL) and wireless reception in the application can both leave pending work for the SSBL. Its installer identifies the destination from staged content, rejects unknown formats, checks a destination limit and copies after erasing. It clears pending work on success. A failed attempt can leave that work pending.

### Requirements and specification

Assume one writer at a time. Each receiver supplies a completed record before installation. The host uses a fictional application and a data destination. Require a recognized header matching the intended target, equal nonzero declared and received lengths, and a bounded payload. Unlike the observed header dispatch, this exercise explicitly cross-checks the intent and an independent receive count. A missing completion flag prevents all writes. A failed copy leaves pending set and may alter the selected destination.

## Decision Drivers

- Keep destination selection consistent across receivers with different completion rules.
- Preserve the previous destination during reception within a budget for one shared candidate.
- Distinguish refusal before writing from an interruption after writing starts.

## Considered Options

| Layout | Space and concurrency | Destination policy | Failure during replacement |
| --- | --- | --- | --- |
| Direct writes by each receiver | No candidate space needed, requires destination exclusion | Both receivers must implement the same checks | Even a receive failure can disturb the destination |
| Separate inbox for each receiver | Can hold competing downloads at additional storage cost | One installer can arbitrate, needs an ordering rule | A failed copy can damage the destination even with two inboxes |
| One shared inbox | Fits the budget, requires exclusive access through installation | One installer can ignore the transport after admission | Receive failures stay separate from replacement failures, but copying can still stop partway |

## Decision and rationale

Use a shared candidate and route on validated content. An early design routed on a type field saved by the receiver. The content already carries that fact, so the field had to be maintained twice and could be left unset. The transport only identifies the test case. With serialized producers there is no useful ordering decision to justify another inbox. Checking the intent too catches a recognized but surprising header before it can redirect a write. A mismatch leaves the candidate pending for diagnosis.

## Consequences

**Gains.** Identical inputs reach identical decisions over both routes. Inspecting the two destinations distinguishes a rejected candidate from an incomplete replacement.

**Costs.** A pending failure occupies the slot. A permanent rejection needs an explicit discard or replacement policy outside this example. An archived early implementation cleared the flag whatever the outcome, which avoids repeating a failing installation and discards the reason to try again. A retained flag supplies no guarantee of rollback or recovery after power loss. Two matching labels can also be wrong together, as with a loader image packaged under an application header.

**Revisit when** downloads must overlap, receivers cannot agree on completion, or the previous image must remain bootable through replacement. That last requirement needs a different storage and activation design.
