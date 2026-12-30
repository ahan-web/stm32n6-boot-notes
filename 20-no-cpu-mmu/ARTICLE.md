# I moved the weights to PSRAM. What had to change on an STM32N6 without a CPU MMU?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![STM32N6 copies weights from NOR to PSRAM for the NPU while a Linux driver maps a kernel copy for DMA](cover.png)

*My startup code knew where it had put the bytes. I had to look in a different build output to find out where the accelerator would ask for them.*

## Two searches for the same buffer

I could follow the copy from beginning to end. The application opened a path to external memory, read the model weights from NOR flash into PSRAM and checked the beginning of the copy. Then I went looking for the line where it passed the destination pointer to the neural processing unit.

For this network, looking through the argument list of the inference call was a poor way to find the answer. The location had already been chosen when the network was generated. I could change the destination of the startup copy, rebuild the firmware and still have a network prepared to read somewhere else.

That mattered because I had two perfectly good reasons for keeping a copy of the same bytes in different places. I wanted the weights to survive power loss. I also wanted to run inference without depending on the NOR interface staying available for memory-mapped reads. Flash was the source at startup. PSRAM was where I wanted the network to find its constants for the rest of the session.

There was an awkward way to get this wrong. If both memories remained readable and held identical weights, even a good inference result could leave me wondering which copy I had just tested.

## What an old pointer would read

Take a CPU pointer into the old memory-mapped NOR window. Assume the controller still presents the same mapping, the read is permitted and we have dealt with any cached data. After the copy, a load through that pointer still selects NOR. Change the controller to indirect access and I have lost the basis for making that load. I would have to check the bus response and fault state before saying what happened on a particular attempt.

That is a prediction about an old reference. I have no trace of a stale pointer causing the failure I describe below.

The Cortex-M55 in the STM32N657 uses a physical system address map. This Arm M-profile core has no general-purpose CPU memory management unit (MMU). An ordinary CPU load supplies an address in that map without a per-process page table translating it first. The system can still provide aliases for a memory, and hardware can change what a window exposes. Two numeric addresses can even lead to the same storage under different access conditions. None of those facilities gives my application a general way to replace one page behind a pointer while leaving the surrounding pages alone.

I can set up the memory protection unit, or MPU, to restrict writes or instruction fetches and to describe memory attributes for a region. If I mark the old region read-only, I have changed what the CPU may do there. I have done nothing to redirect a read to PSRAM. The graphics unit called GFXMMU has its own job mapping graphics buffers. It supplies no page tables for this C pointer.

## Where I made the change

I went back to the earlier placement record. The network had used a pool in the flash window for its constants. The references appeared in multiple places in the generated description. Editing one occurrence by hand would have left me with the problem of finding all the others, then doing it again on the next build. I also considered redefining the runtime's address translation so that a flash address would come out as a PSRAM address. It would have left the generated file untouched. Then I followed the references and found that only some of them went through that translation. The others used the base address directly, so the network could have ended up reading from both memories.

I found the change in the memory pool description used to generate the network. The revised description offered PSRAM as the external pool for constants and left the NOR pool out. On the firmware side, the build selected the startup copy path. That code checks whether PSRAM is mapped and refuses the copy if the check fails.

I followed the regenerated output past the list of available pools to the references used for weights. Their base agreed with the start of the destination used by the firmware. Offsets within the pool selected the individual pieces of data.

The distinction between the beginning of a stored image and the beginning of its payload matters here. The flash reader knows how to find the weight bytes within the stored material. The application copies those bytes to the base expected by the network. My plan had reserved space for the header at the start of PSRAM, and the layout I generated didn't. Carrying the header over to that base would shift every weight by the length of the header. A check that compared two copies of the same wrong slice could still pass.

I checked the application linker script too. It placed the running firmware in internal SRAM. The network used absolute pool addresses for these weights, so there was no application section I could slide across to PSRAM to fix the references. ST also supports other arrangements, including relative placement. The useful question for a new build is which tool gets the last word on this particular buffer.

https://dev.st.com/edge-ai-docs/st-edge-ai-core/4.0.1/en/docs/user-manual/core-neural-art-memory-initializers.html

## The same question at boot

I had faced a similar choice with executable code. In an early execute-in-place (XIP) build, startup reset the external interface while the CPU was fetching instructions through it. Execution stopped. In the load-and-run build, the loader copied the application into internal RAM and took the entry point from the RAM image. I could check the link map against the destination of that copy and the address the loader would jump to.

The linker could tell me where the next instruction belonged. For the weights I had to open the network generator’s output to answer the same question. A CPU page table would give me another way to place executable code. It would still leave me responsible for the accelerator’s references.

## The failure that actually happened

With the PSRAM configuration in place, the CPU could read back the beginning of the weights. The first inference entered a wait and the expected completion interrupt failed to arrive. The copy routine included a CPU data cache clean. There was a second cache on the path the NPU used for external memory.

I found an initialization hook that had left the AXI cache and its RAM without the setup they needed. The correction supplied clocks for both and reset the cache controller before enabling it. The runtime also had to restore the external memory interface when bringing that path back into use. After the changes, inference returned and the application consumed results again.

Several things changed together during recovery, so I cannot isolate the contribution of each one. The missing CPU MMU mattered when I had to decide what to do with the old pointer. I have no reason to blame it for the missing interrupt. Even on a processor with virtual memory I would have to check the address the device actually used.

## How I would move the same weights under Linux

Imagine a Linux process on a Cortex-A application processor with the CPU MMU enabled. I will use a driver that accepts a copy of a small weight buffer. This is a design example based on the Linux DMA documentation. It keeps the device transfer simple enough to follow without introducing a user page pinning scheme.

The process allocates space and reads the weight file into it. Its pointer is a virtual address in that process. As the process touches the buffer, the kernel can establish mappings to physical pages. The CPU MMU uses translations derived from the page tables, often finding them in its translation lookaside buffer. A second process can use the same numeric pointer for entirely different data.

There is a concrete example of what that indirection buys me. Linux documents how page migration can move eligible pages between memory nodes while a process keeps its virtual addresses. The kernel coordinates access, moves the contents and updates the mappings. Code holding a pointer into the buffer can keep using it. This example concerns movable pages in a running system. Reading a file into a new allocation still gives the application a separate buffer, and a device transfer already in flight imposes its own lifetime constraints.

https://docs.kernel.org/mm/page_migration.html

Now the process submits the bytes. In my example the driver validates the length and copies from the user address into a suitable, physically contiguous kernel allocation. The driver has a kernel virtual address for that allocation. The original user pointer still describes the source, and the kernel copy has its own backing storage. I chose to pay for the copy so the process can reuse its input once the driver has accepted the data.

## Which address goes into the device?

The Linux kernel's Dynamic DMA mapping Guide has a worked example for mapping a single region. Its network driver example also illustrates why the direction matters. Receiving a packet lets a device write into memory. Sending weights to an accelerator runs in the opposite direction.

For a device reading the weights, the driver maps the kernel buffer with dma_map_single using DMA_TO_DEVICE, checks dma_mapping_error and programs the device with the returned DMA address. It keeps the mapping and storage valid until the device has finished reading. Then it can unmap and release them.

A platform with an I/O memory management unit (IOMMU) can translate that device address to the physical memory behind the kernel buffer. On another platform the DMA address may happen to equal a CPU physical address. The driver uses the mapping result in either case. If I keep a streaming mapping across transfers, I also have to follow the API's ownership and synchronization rules when the CPU touches the buffer again. A translation cached by the CPU tells me nothing about whether a device sees the latest bytes.

https://docs.kernel.org/core-api/dma-api-howto.html

The same caution applies to the N6 for a different practical reason. Before putting a CPU address into a DMA descriptor I check the master's reachability, the address representation it accepts and the security attributes of the transaction. The Resource Isolation Framework can reject a master's request on the basis of its security state, privilege or compartment even when a CPU read succeeds. A task running under an RTOS can have restricted MPU regions too. Switching those permissions can isolate tasks without giving each task a private translation of the weight buffer.

## Where I would put the first breakpoint

For a bad user pointer on Linux, I would start with the process mapping and the access that faulted. Some page faults are routine and the kernel resolves them. If submission succeeded but the device reported a fault, I would inspect the mapping returned for that device, its length and lifetime, and any IOMMU fault report. Before comparing addresses I would establish which buffer the device was meant to read. In this driver the user allocation and the kernel copy can have entirely different lifetimes.

On the N6 I can start before the application even runs. I put the generated constant range next to the intended copy destination and check that the startup code will make the external window available in time. At runtime I check the payload at that destination, then follow the device transaction and completion separately. That order would catch a disagreement between two builds even if I happened to leave a perfectly usable old copy in flash.

Neither system gives me a timing guarantee from the presence or absence of translation alone. A miss in an external memory cache or contention for the bus can change how long a read takes on the microcontroller too.

I still describe this work as SoC bring-up. A microcontroller can itself be a system on chip. Coordinating boot stages, memory controllers and several bus masters felt familiar from application processors. The difference became tangible when I tried to answer a very small question about the weights. If I move these bytes tonight, which references will still find them tomorrow?

## Architecture references

Arm describes region protection in section 9.3 of the Cortex-M55 technical reference manual and address translation in its AArch64 memory management guide.

https://documentation-service.arm.com/static/6622c173fabc8c11c7b53a92#page=153

https://documentation-service.arm.com/static/6489c105153eb247a5450414#page=20

The STM32N6 reference manual covers the system map and isolation hardware. The datasheet describes the graphics mapping unit in section 3.12.

https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf

https://www.st.com/resource/en/datasheet/stm32n657x0.pdf#page=39

Linux explains the relationship between page tables, translation caches and page faults here.

https://docs.kernel.org/mm/page_tables.html

This C example catches a stale NOR reference even when both copies contain exactly the same bytes.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/blob/main/20-no-cpu-mmu/weights.c
