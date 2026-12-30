# Which RS-485 responder owns this sample?

## Context

Only one poll is outstanding. The host expects operation four and one word. A node becomes known after its first intact matching response. The last value may be zero. Neither a timeout nor a rejected frame may change either history.

## Decision Drivers

A delayed response can be well formed. Discovery order may differ from poll order. A last value alone cannot encode presence.

## Considered Options

1. Store the last bus value globally. This costs little but loses the source as soon as the scheduler advances.
2. Append every intact sender to a roster. This handles new arrivals but also accepts late replies outside their transaction.
3. Reserve one slot per candidate and validate against the pending poll. This costs memory for silent nodes but preserves ownership.
4. Scan again after repeated errors and switch to whichever node answers. An early version of the code did this. It helps a single history recover, but with several histories a switch can change the owner.

## Decision & rationale

Use fixed slots. Treat the first accepted count as discovery, then update only the requested slot. Reject mismatched senders even when their own slot exists. Compare both slots after every poll.

## Consequences

An ignored response leaves a useful history, which may grow stale. Add explicit expiry for live membership. Revisit allocation for large sparse scans and add a freshness mechanism if repeated requests can overlap.
