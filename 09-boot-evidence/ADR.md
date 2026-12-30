# Which boot attempt left the evidence?

## Context

Each reset starts a distinct positive attempt. A trusted early application fault record carries its originating attempt, with zero reserved for absence. An independent observer can identify ROM DFU or application entry for the attempt under review. The two paths are exclusive in this model.

Two investigations shaped the exercise. In one, a button reset booted from flash while a software restart of the same image entered ROM. The button served as the control while peripheral shutdown and other internal reset types were ruled out. Restarts now go through one function. In the other, each fix for an early application fault moved the last marker to a later step, so a single marker could not name the cause.

## Decision Drivers

Silence is ambiguous. A retained record can survive several resets. A fault handler might run before the usual application marker.

## Considered Options

1. Infer ROM entry from missing output. This requires no instrumentation but mislabels silent applications.
2. Prefer the most recent retained fault. This preserves evidence across a reset but assigns old failures to new attempts.
3. Correlate observations by attempt. This exposes conflicts but requires a reliable common boundary.

## Decision & rationale

Classify only a matching early fault as current. Allow it to predate the routine entry marker. Require positive ROM identification and flag contradictory evidence for review. Preserve unknown as a valid conclusion.

## Consequences

The classifier avoids blaming a new attempt for an older fault. A trustworthy attempt identifier and an independent observer cost instrumentation. Revisit exclusivity if a loader can transfer control to ROM without a reset.
