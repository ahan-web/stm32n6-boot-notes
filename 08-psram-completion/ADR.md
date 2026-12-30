# What ended the NPU wait?

## Context

One job may run per trace. Memory must be available before a copy. Submission requires a completed copy, cache readiness and an installed completion route. End of input represents the observation deadline.

In the case behind this exercise, the copied weights were present in PSRAM and the interrupt vector pointed to the right handler. The job still never completed. [Article 19](../19-npu-clocks/ARTICLE.md) follows the cache setup found after those two checks.

## Decision Drivers

A CPU readback and an unrelated wake can both succeed without any completion for the submitted job. Diagnostics should distinguish invalid preparation from silence after a valid start.

## Considered Options

1. Stop at a successful copy. This isolates memory bring-up cheaply but leaves the accelerator untested.
2. Count the first wake as completion. This simplifies waiting but accepts unrelated events.
3. Replay prerequisites and require an explicit completion. This locates the first missing dependency at the cost of extra observations.

## Decision & rationale

Choose explicit completion. Allow cache setup and memory setup to occur in either order. Reject a start with missing prerequisites immediately, even if the trace later supplies them. Ignore unrelated wakes.

## Consequences

A trace can separate timeout from invalid ordering without guessing the failed component. The event producer must establish which job completed. Introduce job identifiers and cancellation semantics before supporting overlapping submissions.
