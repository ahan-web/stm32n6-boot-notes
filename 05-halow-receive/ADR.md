# Which component advances the receive cursor?

## Context

My notes from an earlier Wi-Fi HaLow investigation on my own dev kit show a DHCP success after a bridge correction, then a working TCP session and application messages at a host. Separate migration notes from that work describe a receive cursor advancing too far with overlapping receive mechanisms. Polling, two attempts at direct memory access (DMA) and a hybrid of DMA and interrupts came first. The hybrid passed DHCP, TCP and outgoing messages, then stalled at varying points during a complete firmware download. In the STM32N6 code I wrote for this version, DMA reception is disabled. During normal reception the UART interrupt drains incoming bytes into a software ring. The task consumes binary spans according to announced lengths.

### Requirements and specification

The exercise assumes a sub-GHz HaLow modem and a network requiring a lease followed by TCP. Test one known frame, including an embedded newline, across the end of a ring. Each arrival advances the logical write position once. Use an independent arrival count and compare the contents. Samples are bounded to fit even with the injected extra increments. A missing lease identifies a failed checkpoint without identifying its cause.

## Decision Drivers

- Assign ownership of normal capture so an extra cursor advance can be localized.
- Allow task scheduling to be independent of individual arrivals within the ring capacity.
- Separate a transport failure, an accounting error and a content error without relying on printable payloads.

## Considered Options

| Capture path | Ownership | Scheduling cost | What to verify |
| --- | --- | --- | --- |
| Task polls UART directly | One reader with a simple count | Saves interrupt work but depends on timely polling | Check that task delays cannot exhaust hardware buffering |
| DMA owns capture, interrupt only signals | One data mover if the interrupt never consumes bytes | Can batch work, needs synchronization on wrap and notification | Reconcile transfer position with published bytes and repeated notifications |
| Interrupt fills a software ring | One capture routine, task reads only from the ring | Task can wait, interrupt work grows with traffic | Compare logical advances with arrivals and check for overrun independently |

## Decision and rationale

Choose the interrupt producer and a length-aware task consumer. During normal reception only the interrupt reads the receiver, and the task reads only the ring. An earlier version without DMA still let the task read the hardware and lost bytes. My implementation gives a concrete place to inspect each write. Keeping DMA as the sole producer could also satisfy the ownership rule, but requires a separate demonstration of position tracking. The historical overlap is a reason to check that contract carefully.

## Consequences

**Gains.** A connection can succeed while the local cursor test fails. A correct count can coexist with wrong content.

**Costs.** Reception can cost an interrupt per byte, which I accepted in exchange for a single owner. The interrupt must keep up and the ring can fill. An independent count is available in a fixture and harder to obtain on a live path.

**Revisit when** measured interrupt load, missed bytes or task delays exceed the operating budget, or a DMA implementation can demonstrate exclusive capture across wraps.
