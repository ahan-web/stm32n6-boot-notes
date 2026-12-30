# Which SRAM bank should hold the next input on an STM32N6?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![CPU_NOC and NPU_NIC routes to AXI SRAM and the CPU write to the network input in AXISRAM5](cover.png)

*I followed a short copy into AXISRAM5 and found two different tools making decisions about the same chip's memory.*

## The copy I would like to lose

There is a copy near the end of my input preparation code that looks like an easy saving. The CPU has already done the arithmetic. The values are in the right integer format. All that remains is to move them into the input buffer that the network runtime has just described to me.

Why keep two places for those values? I could ask for the destination a little earlier and have the last step of preprocessing write straight into it.

Before touching the loop, I wanted to know how early I could safely get that pointer. I also wanted to know what else would be using the memory while the CPU was filling it. If preparing the next input meant waiting for the previous inference to finish, removing the copy might buy me a longer wait.

I started with the application memory map. It showed where the firmware ran and where I had reserved space for another subsystem. I could account for the stack and ordinary static data. I could find the code that did the copy. The destination of the copy was much harder to spot.

## A buffer the linker did not choose

In this build the application asks the runtime for the input description, obtains its start and length, copies the prepared values and handles any remaining space. It also cleans the CPU data cache over the input range before handing it over. That gave me a useful place to start working backwards. Who supplied the start and length?

The generated network described an input in AXISRAM5. The memory pool description offered the compiler AXISRAM3 through AXISRAM6 for working storage. It also described an external pool in PSRAM for constants. I could follow a weight reference to that external pool and an input reference to internal SRAM in the very same network.

The application linker script told a complementary story. The running image occupied part of AXISRAM1, with a separate reservation for USB memory. I could make the application smaller and see more headroom in that region while the network continued to use exactly the same input location.

This is why I like to start with one actual buffer. An entry in a pool description tells me what the compiler was allowed to consider. A reference in the generated output tells me what this build will use. A linker map tells me what else I may have put there. I need all three before I offer a supposedly free range to another part of the program.

For example, a gap after the input looks inviting if I use only the number of elements the model consumes. The generated description also specifies a limit for the allocation. I check that boundary, the alignment needed for cache maintenance and any temporary use of the range before I call the gap available. Sharing a cache line with an unrelated writer can make two otherwise separate allocations interfere.

https://dev.st.com/edge-ai-docs/st-edge-ai-core/4.0.1/en/docs/user-manual/core-neural-art-memory-initializers.html

## Drawing the routes into SRAM

On the STM32N657, the banks have different neighbors. The CPU and other high-bandwidth masters use the CPU_NOC interconnect for local access to AXISRAM1 and AXISRAM2. On the accelerator side, NPU_NIC provides a direct path from the NPU to AXISRAM3 through AXISRAM6. The two interconnects communicate, so a CPU can prepare an input in a bank on the accelerator side.

That last trip is the one my copy makes. From the CPU's point of view it is a series of stores followed by the work required to make the data visible. From the accelerator's point of view it leaves an input on a local route. If I move the input to a bank convenient for CPU stores, I also change the route taken by the reader. A benchmark of the stores alone could recommend a placement that costs more over the whole inference.

The reference manual describes an interleaving option for the group of banks on the NPU side. That makes the distinction between an address range and a physical traffic pattern important. I can identify the range containing the input from the generated description. To argue that two streams use independent banks, I would also need the active interleaving configuration and the pattern of addresses issued by each stream.

I would be especially wary of a drawing that assigned each master its own color and then shaded entire banks in that color. Local access describes an available route. Exclusive use is a decision I have to enforce in the memory plan.

https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf#page=159

## Could I use tightly coupled memory?

For a CPU routine on a tight schedule, I would consider instruction TCM for the routine and data TCM for its private working set. A small accumulation loop that keeps touching the same state is a reasonable candidate. The interesting comparison is how much of that state has to travel further once the loop finishes.

One detail made me redraw the boundary around that memory. On this device the NPU interconnect also provides a path to CPU TCM. I would check the target, the configured memory split and the permissions for the intended master before planning a shared allocation there. I would also check what the startup code already places in that range.

Suppose I put the preparation state in data TCM and leave the input in AXISRAM5. I can keep the running calculation close to the CPU and pay for one transfer at the end. Now suppose I keep writing partial results directly into the input as I work. The second version can generate many more accesses to the shared destination, even though the final copy has disappeared from the source code. Which version makes sense depends on whether the algorithm can produce each final value once.

These are alternatives I would test. The placement I can verify in the application is the copy into the generated input buffer.

## A block I cannot count twice

External PSRAM gave the weights a home outside the internal working area. Access to that memory involves the external interface, and the NPU can use CACHEAXI for external data. That choice changes the amount of internal memory I am free to allocate.

On the NPU-equipped part I am discussing, the data RAM behind CACHEAXI can serve as addressable SRAM when the cache is disabled and the block is in SRAM mode. The manual calls that space SRAM7. With the cache active I have to take that space off the list of ordinary scratch buffers. It is easy to make both plans look attractive if I prepare the firmware budget and the network budget independently.

The awkward case is a buffer that looks temporary during boot. Say a loader uses the area for scratch space and hands the application a pointer to the last record it decoded. Enabling the cache ends the application's right to rely on that record. I need to copy anything worth keeping elsewhere first. Going the other way requires the documented cache shutdown sequence and a check of clocks and access permissions. For a buffer that has to stay live across inference, that is a strong reason to look elsewhere.

The distinction is specific enough to check against the exact part. Section 3.3 of the datasheet describes the two uses. The CACHEAXI chapter in the reference manual gives the conditions for SRAM access.

https://www.st.com/resource/en/datasheet/stm32n657x0.pdf#page=23

https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf#page=334

## The collision I look for before changing the loop

Imagine I start preparing the next input as soon as the accelerator has read the current one. I need a way to know when that last read happened, and the compiler may already have plans for the space. In one network I generated, the output buffer sat inside the range that held the input. That is a reasonable way to reuse memory once the input is finished. It also limits what the code around the job may do. Filling the output with a marker before a run is a handy way to see whether the accelerator wrote anything. With the output placed after the input, the marker leaves the input alone. With a layout like this one it would land on part of the input just before the job starts. The input's lifetime and the lifetime of the allocation around it are different questions, and I have to ask both again whenever the network is regenerated.

A small drawing helps. I mark the time the CPU first writes a sample and extend the line to the point where the runtime promises the range is available again. Underneath I draw the next batch starting as early as the application permits. If the lines overlap, I need two independent ranges or a later start. Moving the second line to another bank only helps if the compiler and the linker both leave it available.

The same drawing has a place for external traffic. A job reading weights from PSRAM may run alongside other transfers through the same controller. A cache hit can keep a read off that interface. A miss can bring it back at exactly the time another master needs it. The pool's latency description is useful input to the compiler, but it cannot tell me which of those events occurred during a particular run.

## How I would decide whether to remove the copy

My first comparison would leave the network layout alone. I would run the current preparation and copy path, then try writing the final values directly into the same runtime buffer during a time when I know it is free. I would keep the input sequence fixed and compare the bytes at handoff, including padding, before comparing the outputs. This would catch a surprisingly easy mistake when the final loop writes fewer bytes than the runtime expects.

The timing needs three boundaries. When did preparation start, when did the handoff including cache work finish, and when could the application use the result? I also want a count of the times the producer had to wait for space. A shorter handoff is of limited interest if the producer spends the saved time waiting to begin. A second run with a representative concurrent transfer would tell me whether the result survived the traffic I actually care about.

Changing the pool layout comes last. Regenerating the network gives me a new set of ranges to inspect. Did the compiler also move the working buffers or change the execution schedule? If so, I have a comparison of two generated layouts. It will take another experiment to tell how much the choice of input bank contributed.

I have no measured bandwidth advantage to report for the alternatives. For now I would keep the copy. It gives the producer somewhere to work while the runtime owns its range, and it gives me a precise point at which to inspect the input. The evidence that would change my mind is a safe earlier handoff and a shorter path to the next usable result.

Try moving the next write one step earlier in this C example to see when two buffers start competing for the same slots.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/blob/main/18-axi-memory/placement.c
