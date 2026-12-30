# Which events need their own slot?

## Context

Samples carry values in arrival order. The sample store has two slots and rejects overflow. A separate pending condition means one or more blackout indications were observed since the last take. Repeated indications may merge.

## Decision Drivers

Sample order matters even while a notice is pending. A full sample buffer must leave the local notification path available. The notice consumer needs no edge count. A rejected write must leave the storage of accepted entries alone, which a queue of pointers into a reused pool does not guarantee by itself.

## Considered Options

1. Use one shared FIFO. Ordering is convenient but a full queue needs reserved space or a drop policy for urgent notices.
2. Use separate queues. This preserves each event payload but requires another finite capacity and overflow policy.
3. Combine a sample FIFO with a pending bit. This isolates capacity with minimal storage but loses multiplicity.

## Decision & rationale

Use the pending bit for the condition. Taking it clears it once. Use a ring for samples and reject a new value explicitly on overflow. Check that servicing a notice leaves queued values in order.

## Consequences

The example shows coalescing and independent capacity. A real interrupt and thread need a synchronized take operation. Reconsider a counted channel when each edge has its own timestamp or payload.
