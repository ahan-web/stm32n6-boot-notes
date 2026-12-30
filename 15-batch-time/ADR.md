# When can a batch leave the sender?

## Context

One batch may be outstanding. A synchronized anchor relates a local millisecond tick to a synthetic UTC millisecond value. Ticks are in the same short session without wrap or overflow. The exercise rejects earlier ticks and requires a receipt matching the batch identifier and row count.

An earlier version of the application sent local ticks and let the server work backwards from arrival. That kept the device simple and folded transmission delay into the capture time. The device now does the mapping and holds back batches until it has a reference.

## Decision Drivers

A send time obscures the spacing of measurements. A lost receipt leaves the sender uncertain even if the receiver already appended every row.

## Considered Options

1. Remove on socket write. This saves local space but loses the ability to retry an unconfirmed batch.
2. Wait for a matching receipt. This keeps local state until confirmation but retries can duplicate rows.
3. Store durable receipt identities at the receiver. This can suppress repeats but requires an identity lifetime and coordinated storage updates.

## Decision & rationale

Use capture ticks relative to one anchor and the second receipt policy. Deliberately append a retry to a naive receiver to expose the remaining duplication problem. Ignore mismatched and repeated acknowledgements.

## Consequences

A stale or partial receipt cannot release this batch. A retry still consumes receiver space twice. Introduce durable deduplication if repeated effects are unacceptable and revisit clock mapping for long sessions.
