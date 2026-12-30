# Can the next instruction survive a settings save?

## Context

The STM32N6 has boot ROM and RAM but no internal program flash. My design uses one external NOR for firmware, staged downloads and settings. An intermediate build also read weights directly from that device. The application must persist a new interval while running and recover it on restart. It must receive an update without erasing the installed image. A pending request survives the intended reset so the second stage can install the candidate and clear the request on success.

Execution in place (XIP) and load and run (LRUN) describe where instructions come from. Memory-mapped and indirect describe how XSPI serves requests. The first loader can execute in RAM while copying a second stage through a mapped window. The writers here need that window closed for indirect erase and program commands, even across different sectors.

## Decision Drivers

In an early XIP build, resetting the interface at startup interrupted instruction fetch. Changing its clock also disrupted execution. The XIP settings save in the example is hypothetical. Neither startup failure involved a settings write.

During a long erase, even a timeout can need a tick handler, a vector, a library routine and constants. Each must remain available. The next client must also inherit a usable protocol, clock and controller state. A remembered initialization can outlive them all.

## Considered Options

| Approach | What can run during a save? | Cost and conditions |
| --- | --- | --- |
| Keep XIP and move a small writer into RAM | Only the audited RAM path | Saves image space in RAM. Recheck interrupt, fault and data dependencies for every build and restore mapping before returning. Repeat for installation. |
| Load both writers into RAM | The entire active image, subject to its data dependencies | Copy each image at boot and budget RAM for code and working data. Coordinate mapped readers. |
| Give settings an independent device and interface | XIP can continue through a settings write | Adds hardware and a driver. The installer still needs a way to replace boot storage safely. |

## Decision and rationale

Run the second stage and the full application from internal RAM. After copying the second stage, the first loader requests teardown and flash reset. The second stage initializes its own access and loads the application with an indirect read. Check the copied span, vectors, entry point and read-only sections at each handoff. This makes the execution path easier to review as the installer and application evolve.

In an intermediate build, inference left NOR mapped. The indirect driver trusted its earlier initialization and the next erase failed. Finish outstanding reads, check teardown, invalidate that state and initialize indirect access again. A later inference would need its own verified remap. On my own dev kit, I confirmed that the subsequent design copied weights into PSRAM on another interface and kept parameters in internal RAM, removing this NOR reader.

## Consequences

The writers can change NOR access while their code stays available. Images compete with working data and copying adds startup work. Moving weights adds another copy. Shared clocks and routing still warrant coordination.

A successful write needs a separate restart check. An earlier investigation of my setup recovered the chosen value after changes to both clock setup and status polling. Timing margin remains unknown. Staging protects reception only. A failed installation or interrupted sector rewrite needs its own recovery plan.

Revisit if RAM runs short, measured startup misses its budget, another mapped client appears or concurrent reads become demonstrably safe. Test distinct saves before and after inference, restart, then run inference again for each supported reset path.
