# Who Owns RIF Configuration Across Boot Stages?

## Context

An early architecture decision record (ADR) assigned Resource Isolation Framework (RIF) setup to the first-stage bootloader (FSBL). Looking for a configuration function seemed to confirm it. Following the calls gave a different answer.

| Stage | Evidence from the startup path | What it establishes |
| --- | --- | --- |
| FSBL | The setup routine survives behind a disabled build switch. Startup also skips the call. | Restoring the switch alone would leave the routine unreachable from startup. |
| Second-stage bootloader (SSBL) | Startup calls isolation setup just after clock setup and before dependent drivers. Its body configures bus masters and peripheral targets. | This is where the reviewed path issues the configuration calls. |
| Application (App) | Startup calls a similarly named hook. Its body is empty. | A breakpoint at the hook can fire without any policy write. |

An earlier revision had both loaders configuring some of the same resources. The list had grown from peripherals to the clocks, pins and PHY behind them, so each addition had to be made twice. A subsequent change disabled the FSBL module and removed its call while retaining the SSBL setup. That explains how the older ADR and the current source can coexist. Source history alone cannot establish the state of a running device or every reason behind the change.

### Specification for this example

- The FSBL can load the SSBL without using a fictional transfer engine or its mailbox. The SSBL needs the first transfer before it can start the App. The App needs the same transfer afterward.
- The SSBL has authority to configure both ends. The engine stays idle during setup. The App must work without configuration rights. A jump preserves policy in this model.
- The engine issues a Secure, Privileged request. The mailbox requires both attributes. Software also requires the engine's compartment identifier (CID) to match the worker role. A missing restriction must block submission even if the target would otherwise accept the request.
- A policy change should be reviewable in one image. A maintainer must be able to distinguish a missing setup from a bad handoff without letting an App retry erase the evidence.

## Decision Drivers

1. **First use sets the deadline.** An App fix comes too late for an SSBL transfer. Earlier setup is possible, but the FSBL has no consumer for this policy.
2. **Limit write authority.** Every extra writer needs permission and a rule for resolving conflicting settings. The App only needs to use the engine.
3. **Keep failures attributable.** Compare what the SSBL used with what the App received. A second write between those observations makes a successful App transfer ambiguous.
4. **Keep updates local.** Changing the mailbox requirement should have a clear owner even when the loaders and App ship independently.

## Considered Options

| Option | First use | Authority and exposure | Maintenance | Debugging |
| --- | --- | --- | --- | --- |
| FSBL installs the whole policy | Ready before either consumer, including an earlier recovery path | One writer, but the engine has its attributes earlier than needed | One definition, but revisions require changing the first loader and restoring its disabled path | One setup site, with an extra handoff to inspect before first use |
| SSBL installs the whole policy | Ready just before its first transfer, provided every consumer goes through SSBL | One writer with no App setup rights. Requires a trusted SSBL | One definition beside the first consumer. Older SSBLs must remain compatible with newer Apps | Compare the first transfer and App entry directly. A missing SSBL blocks both |
| FSBL sets the engine, SSBL sets the mailbox | Can meet the deadline if both halves run in order | Each loader can have a narrower job if permissions allow. The engine must stay idle across a partially configured handoff | Each half can evolve separately, but compatible pairs need a defined contract | Each setting has a known writer, but a failed transfer requires inspecting two images |

## Decision

**The SSBL alone installs this policy.** It configures the engine and mailbox after clock setup, checks the resulting pair before first use, then passes the same state to the App. The App checks before submitting work and leaves any mismatch intact.

The strongest case for the FSBL is a resource needed to load the next image. Here the FSBL can already complete that job. Moving setup back would require enabling the module and restoring the call, then removing the overlapping SSBL writes. That would put the policy one jump further from the first useful test without serving an earlier consumer.

Splitting the work would make sense if the loaders had different configuration rights. Here one trusted stage can set both ends. A change to the engine could otherwise reach an older mailbox policy, leaving two individually plausible configurations that fail together. Keeping the pair in one image removes that particular version mismatch.

## Consequences

**Gains.** There is one place to review a new requirement. A denial at first use directs attention to the SSBL setup and the request attributes. If that check passes and App entry fails, compare the inherited state before any driver tries to repair it.

**Costs.** A direct launch of the App lacks the required setup. Updating the App alone cannot grant a new capability. A release that changes the contract must test the supported loader and App combinations. A single writer is a software convention here. Enforcing it on hardware requires a separate review of privileges and locks.

**Revisit when** the FSBL itself needs the engine, a recovery path skips the SSBL, a reset clears policy, the SSBL loses configuration authority, or the App needs a narrower policy. In the last case, leaving the boot permissions in place would defeat the new requirement.
