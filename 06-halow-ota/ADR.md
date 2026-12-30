# What closes a HaLow application update?

## Context

The STM32N6 application checks for an offer over Wi-Fi HaLow and compares versions locally. An earlier revision compared them on the server. Moving the decision to the device kept the server simple with many devices. It prepares storage before requesting the payload. The server reloads its catalog for both operations, a change made so that a replaced build appears without a restart. The receiver checks CRC32 over the input and records pending work before requesting reset. The second-stage bootloader (SSBL) handles installation. A historical success summary lacks a continuous trace tying a particular offer to the running version in this revision.

### Requirements and specification

For one attempt, assume a stable offer, successful storage writes during reception and reliable observations of each attempted operation. Compare a nonempty promised length with the exact received count and require a matching CRC outcome. Exact equality is a host requirement. The reviewed receiver enters verification once the count reaches or exceeds the declared size. Retain the expected release across reset in an external observer. Require a fresh version report from the running App. A missing report and a different release must remain distinguishable.

## Decision Drivers

- Delay the request until the receiver has prepared storage and paused conflicting work.
- Yield the processor while waiting for that pause. The update task has the higher priority, so a busy wait can starve the work it is waiting for.
- Assign evidence to the component that can observe it across a reset.
- Separate a transfer integrity result from release identity and publisher authentication.

## Considered Options

| Completion rule | Evidence and coverage | Across reset | Cost and ambiguity |
| --- | --- | --- | --- |
| Server finishes sending | Easy to log, lacks device receipt and CRC outcome | No continuity needed | Low effort, can count a failed receive as complete |
| SSBL reports a successful copy | Includes device installation, misses App startup | Requires a pending record and loader evidence | Handles sender uncertainty, still accepts an unusable App |
| Observer matches a fresh App report after successful copy | Covers the running release in addition to earlier steps | Must retain the offer and relate the report to this attempt | More instrumentation, honest uncertainty on silence |

## Decision and rationale

Let the device request the payload once ready. Close the exercise only when the observed App release matches the offer after a successful copy. A controller can receive all bytes and still fail to apply them. A loader can finish copying without the expected App ever reporting. Checking both observations narrows the failure without guessing why the App is silent.

## Consequences

**Gains.** The same transfer can lead to different diagnoses after reset. An unchanged release needs no download.

**Costs.** A real observer needs durable correlation and a reporting deadline. A mutable catalog could invalidate the stable offer assumption. A matching CRC cannot establish publisher identity. Version labels alone cannot distinguish different builds sharing a label.

**Revisit when** offers can change during a pull, the App cannot report independently, or an authenticated release identity or health check is required.
