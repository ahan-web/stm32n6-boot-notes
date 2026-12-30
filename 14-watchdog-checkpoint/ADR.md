# How far did the previous boot get?

## Context

A reader receives the preceding session number, an independent reset indication and one retained record. A record names the last milestone written. Only supervisor progress is mandatory in the separate service eligibility exercise.

## Decision Drivers

Old records and interrupted writes can outlive the execution they describe. With a single record, a milestone that never appeared is evidence only if the order of writes is known. Operators need a useful last observation without assigning a cause to a worker outside the required set.

## Considered Options

1. Record only the reset indication. This is compact but gives no progress history.
2. Trust the last milestone unconditionally. This gives a specific report even when it belongs to an older run.
3. Validate session and integrity after checking reset cause. This costs retained metadata but can return an honest unknown.

## Decision & rationale

Use the validated milestone. Report a non-watchdog reset independently. For a watchdog event, discard missing, damaged or stale records. Check service eligibility separately using a required channel mask.

## Consequences

A credible checkpoint narrows the search but cannot identify the stalled operation. A supervisor can remain eligible while a worker is silent. Revisit required channels and their deadlines when worker progress becomes mandatory.
