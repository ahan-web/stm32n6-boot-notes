# Which copy of the weights will the device read?

## Context

An STM32N6 application keeps a persistent image in NOR. It needs to read the payload into PSRAM at startup so that inference can continue after mapped NOR access ends. The generated network in this design uses absolute constant pool references. An application linker change alone leaves them untouched.

The Cortex-M55 here has no general-purpose CPU MMU. An MPU can restrict writes and set memory attributes. It cannot redirect an existing CPU load through a process page table. With the old window still readable, both pools can produce the same bytes. An MCU can itself be a system on chip with several masters and distinct access paths.

## Decision Drivers

Keep the header out of the payload. Verify the destination range, every generated reference and the device's access to that range. A correct CPU read proves too little about the next master. The plan must also define when each buffer can be reused.

## Considered Options

| Placement | How does the device find the data? | Cost and conditions |
| --- | --- | --- |
| Keep constants in mapped NOR | Retain the existing generated pool | Saves a copy and PSRAM. Every job needs the NOR window, complicating writes. |
| Regenerate for fixed PSRAM | Select PSRAM as the constant pool and copy the payload to its base | Costs startup work and reserved space. Firmware and network builds must agree on the layout. |
| Remap addresses in the runtime | Redirect flash addresses as they pass through a translation macro | Leaves generated files alone. Covers only references that use the macro, so direct base addresses still need a patch. |
| Bind a pool at runtime | Supply a base to a runtime that supports relative placement | Allows later placement changes. Requires compatible generated output and validation of offsets, alignment and lifetime at each binding. |

## Decision and rationale

Regenerate for PSRAM and leave NOR out of the eligible constant pools. Check the generated base and offsets against the startup copy and verify the payload independently. This matches the fixed layout and removes the runtime dependency on mapped NOR. The stale reference in the example is a deliberately constructed counterexample.

### A Linux comparison

On a Cortex-A running Linux with its CPU MMU enabled, the kernel can migrate an eligible page and preserve the process virtual address. The comparison driver takes a separate kernel copy. It maps that buffer for a device read, checks the mapping result and gives the device the returned DMA address. It retains both storage and mapping through completion. The user can reuse the original after the copy. CPU page migration supplies no update to the network's pool references or the driver's device mapping.

## Consequences

Firmware and generated output now need a joint placement check on each rebuild. Revisit binding if layouts become dynamic or the copy exceeds the startup budget. Check visibility, cache setup and interrupt delivery independently. The observed missing completion interrupt led to work on accelerator cache initialization and external access. There is no evidence that the lack of a CPU MMU caused it.
