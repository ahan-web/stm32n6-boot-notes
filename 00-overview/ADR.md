# When may the next client take control of shared flash?

*Proposed design for a hypothetical system. The host examples exercise individual failure cases. Verifying the full protocol requires target observations.*

## Context

A loader copies an application into RAM. The application alternates between reading a table through a mapped flash window and saving settings through indirect commands. The loader can finish its copy and the application can reach its entry point while the controller still accepts mapped reads. What state should each client promise its successor, including across the jump into the application?

### Requirements and specification

- Assume every client can stop issuing requests. Code, handlers and data needed during a transition are accessible independently of this flash. The system can block new requests, observe outstanding activity and disable the mapping.
- A writer needs exclusive access. A reader must be able to use the table again after a save in the same boot. No client can assume which operation ran last.
- The loader and application can change independently. On an uncertain handoff, the receiver must withhold access and preserve the first failed check for diagnosis.

## Decision Drivers

The jump replaces the software keeping track of users. A runtime mode change keeps that software alive but may invalidate what a driver remembers. The design must handle both boundaries, keep the set of supported transitions small and account for the cost of reopening a working configuration.

## Considered Options

| Handoff rule | Protection against overlapping access | Coupling between clients | Work on the normal path |
| --- | --- | --- | --- |
| Pass a live mapping with a description of its state | The receiver must validate the mapping and account for every existing reader before a write | Both images must interpret the same mode and reader records | Consecutive reads can reuse the mapping |
| Let each outgoing client prepare the next mode | The sender must drain requests and know which access to enable next | Each sender must track its possible successors and their requirements | A predictable sequence avoids redundant setup, but a changed request can force another switch |
| Return the controller idle and unmapped | The sender drains activity and the receiver checks the idle state before enabling access | All clients share a release rule and configure their own mode | Each transfer of control incurs teardown and setup |

## Decision and rationale

**Require an idle, unmapped controller at each change of owner.** The loader need not predict whether the application will read settings or open the table first. A runtime driver can keep the mapping across reads while it retains ownership.

The outgoing owner blocks new submissions, waits for current users and any flash operation to finish, disables the window and verifies that the controller is idle. It invalidates its cached configuration before releasing control. At runtime a single arbiter holds off all other clients throughout the transition. At boot the loader keeps them disabled through the jump.

The receiver checks that the window is closed and the controller is idle. It then configures its own access, including any required device protocol and cache maintenance. It admits requests only after verifying that setup. If either side detects a mismatch or times out, keep new requests blocked, record the phase and enter recovery from RAM. An idle controller alone cannot establish that a queued reader will stay quiet.

## Consequences

**Gain.** A failure to close the previous access can be distinguished from a failure to open the next one. A useful acceptance test starts at loader exit, reads a known table, saves a changed setting and reads the table again before reset. Check persistence separately after restart. In a negative test, hold a reader active and verify that the writer never issues an erase.

**Cost.** Each owner change adds latency. Every source of requests must participate, including background transfers. The negative test needs an independent way to observe commands.

**Revisit when** a reader must run continuously, hardware cannot expose completion, or measured transition time exceeds the allowed pause. A separate storage interface may then be necessary.

## Related decisions

The [access policy](../01-rif-ownership/ADR.md) determines who has permission. The [RAM handoff](../02-ram-handoff/ADR.md) checks whether the application started. The [execution placement decision](../17-xip-load-and-run/ADR.md) explains how the transition code can keep running while the window is closed.
