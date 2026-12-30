# Who can confirm a RAM handoff?

## Context

The STM32N6 boot path I traced on my own dev kit has a first-stage bootloader (FSBL) configured to load the second stage (SSBL) into RAM. The SSBL reads a fixed span for the application (App), checks the initial stack value against a range and tests the low bit of the entry value. It requests USB shutdown, quiesces tick and interrupt state, selects the App vector table and stack, and calls the entry through a function pointer. During an earlier silent launch, an older App ran through the same install, load and jump. That control moved the investigation from the loader to the new image. A later report from that work includes an App heartbeat. That log is disabled in this version of my code.

### Requirements and specification

The host must classify an observation without branching to an image. Assume a single boot attempt and reliable facts in stage order. Reject an earlier failure even if later fields claim success. Require both copies, both vector checks, quiet loader sources and the new context before considering App evidence. Missing evidence must have its own result. Quiet sources and correct context are explicit test inputs, stronger than seeing setup calls.

## Decision Drivers

- Identify which loader failed while the previous context can still report a problem.
- Keep a bad vector distinct from a valid vector used with stale execution state.
- Allow a silent App without manufacturing a successful launch or diagnosing a crash.

## Considered Options

| Evidence policy | Copy and vector faults | Inherited state | Silent App |
| --- | --- | --- | --- |
| Stop at the last SSBL message | Simple to capture and localizes early rejects | Misses shutdown and context selection that follow the message | Easy to count attempts, easy to overstate success |
| Use only an App signal | One positive observation proves progress into App code, but loses the earlier failure site | Can observe effects in the App, provided it starts | No way to separate silence from a loader failure |
| Order loader evidence and a separate witness | Retains the first failed condition, requires both loaders to supply observations | Can isolate cleanup from context selection, requires independent probes | Reports uncertainty and needs a witness tied to this attempt |

## Decision and rationale

Keep an ordered record and issue a positive entry verdict only with App evidence. A stack failure takes precedence over a later positive flag. That choice catches an inconsistent record without pretending to explain how the flag was collected. An App signal alone would make the two failed copies indistinguishable. A loader message alone can precede the very fault being investigated.

## Consequences

**Gains.** A reviewer can remove one fact at a time and see exactly where the claim stops.

**Costs.** Real instrumentation must survive the transition and correlate observations with the same boot. Losing the witness leaves entry unresolved.

**Revisit when** a loader is bypassed, the App runs directly from storage, or an independent trace can identify the first executed App instruction. Those cases change the evidence required.
