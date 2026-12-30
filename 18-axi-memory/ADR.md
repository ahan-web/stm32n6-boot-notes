# When can the CPU reuse an NPU input buffer?

## Context

The application linker places the running image in AXISRAM1. The network compiler selects an input in AXISRAM5 from its allowed pools. The CPU must prepare the next sample while the current inference may still own the allocation. A handoff must cover the full generated extent, including padding, and respect the visibility requirements of both masters.

In the exercise the image occupies four slots. The generated input needs three payload slots and one reserved slot. Its owner holds all four until release, even if the last input read occurred earlier. These units describe a schedule on paper.

## Decision Drivers

The CPU has a local route to AXISRAM1 through CPU_NOC. The NPU reaches AXISRAM5 locally through NPU_NIC. A CPU store into AXISRAM5 crosses between the interconnects. Check the producer and consumer routes separately. Neither proximity nor unused space in the application map grants ownership of a compiler allocation.

Two live allocations can share a bank. Here each needs exclusive access to its own slots until release. Bank sharing alone tells us little about traffic without the access pattern and interleaving settings.

## Considered Options

| Plan | When can preparation start? | Space and transfer cost |
| --- | --- | --- |
| Stage in AXISRAM1 | As soon as the separate staging area is free | Reserve space beside the image and copy once after release. |
| Write directly into AXISRAM5 | When the runtime releases the whole range | Save the copy and staging area. The producer may wait, and repeated stores cross the interconnect. |
| Alternate two generated inputs | While the other range is busy, if the runtime supports selection | Reserve two ranges and verify both against temporary allocations. Track which job owns each one. |

## Decision and rationale

Keep staging and copy into the runtime's input after release. The producer can work independently and the handoff provides a place to check payload, padding and cache maintenance. Compare actual generated ranges with linker reservations whenever either build changes.

## Consequences

This spends SRAM and a copy to permit overlap in time. Compare the generated input and output ranges on every regeneration. If they overlap, the output cannot be filled with a marker before the job to check that it was written. A shared bank deserves a traffic check even when storage is disjoint. Revisit direct preparation if the runtime guarantees earlier access. Compare identical handoff bytes and outputs, producer stalls and time to a usable result under representative traffic before claiming a gain.
