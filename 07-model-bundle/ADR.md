# Which model pair became active?

## Context

The reader supports layout 2 and graph 8. Weights and preprocessing must carry the same positive compatibility group. At first no code updated the saved version after a model download, so a successful update still reported the old number. Saving before the reset request fixed that case and lets the record precede installation. An installation over USB bypasses the save. The exercise requires a fresh report of the selected pair after startup.

## Decision Drivers

An intact payload can belong to the wrong graph. Support needs to distinguish a failed copy from a stale bookkeeping record.

## Considered Options

1. Ship the entire application. This binds generated code to its assets but requires application replacement for every calibration.
2. Track two independent downloads. This permits reuse of unchanged weights but requires a compatibility table and coordinated activation.
3. Offer one pair with separate validation steps. This repeats unchanged bytes but gives the installer one candidate to accept.

## Decision & rationale

Use the third option. Check layout before interpreting metadata, then integrity and compatibility before the destination verdict. Compare a fresh runtime group with the candidate before consulting the saved group. A stale record is actionable even after successful activation.

## Consequences

The report can identify repairable metadata drift. It needs an independent runtime observation and assumes group identifiers are unique. Revisit the packaging unit if graph changes become common or asset reuse dominates transfer cost.
