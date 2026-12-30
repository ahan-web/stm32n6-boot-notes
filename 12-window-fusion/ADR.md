# Which sensor owns the last inference?

## Context

Each source has independent samples from zero through four. A local rule marks four. A toy model marks sums of at least six across three observations, first on sample three and then every second sample. A failed attempt produces no vote.

## Decision Drivers

The display updates on every sample. Before the first successful inference it must distinguish missing evidence from a negative result. One source must never advance the other.

## Considered Options

1. Wait for both outputs. This aligns inputs but hides early rule observations.
2. Clear the vote between windows. This avoids reusing old evidence but causes gaps even during regular operation.
3. Retain a vote per source. This provides continuity but needs an explicit policy for stale observations.

## Decision & rationale

Keep a circular window, count and optional vote for each source. Replace the vote on a successful scheduled evaluation, including a negative one. Report which positive contributors are present and track availability separately.

In the application behind this exercise, rules were completed first as the whole decision path while inference was switched off. They stayed when inference returned, so the policy that combines the two is permanent and needs its own tests.

## Consequences

The reader can distinguish waiting from an available quiet vote. Memory grows with the number of sources. Revisit expiry and gap handling before interpreting irregular streams or long periods of inference failure.
