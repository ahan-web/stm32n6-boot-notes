# Why I chose load and run over XIP to save settings on a flashless STM32N6

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Executing from RAM while switching one external NOR between mapped boot reads and indirect settings writes](cover.png)

*With no internal program flash, I used one external NOR for boot images and settings. Running from RAM let me take the NOR out of memory-mapped mode to write. Then a different reader put it back.*

## Changing the reporting interval

Suppose I change how often a device sends a report. On a microcontroller running its application from internal flash, with settings on a separate serial memory, I can usually follow that request straight into the storage driver. I can take the serial interface apart and set it up again without wondering where the processor will get the next instruction in the driver.

With the STM32N6 on my own dev kit, I had to ask that question before I could even get to the erase command.

Flashless here means the microcontroller has no internal program flash. It has boot ROM and internal RAM. I needed somewhere to keep the firmware across power cycles. I chose to put the boot images, a download area and the settings on the same external NOR. Sharing that device was a separate decision, and it made a fairly ordinary request to save an interval interesting.

I could give the settings their own erase sector. That would keep a successful erase well away from the application image. It would still leave me with one controller serving both addresses. What would happen to the running program while I changed how that controller worked?

## What stopped before the first diagnostic

My earlier account of the STM32N6 boot and isolation work described an attempt to execute in place, or XIP. The attraction was easy to see. Once the loader had made the NOR readable in the processor’s address space, the application could run there. I could keep more internal RAM for working data and skip copying the application at startup.

One failure came during startup, before the application could accept a settings change. Application startup reused initialization intended for the first loader. It reset the external memory interface while the processor was fetching instructions through it. Execution stopped before the first diagnostic indication. A separate attempt to change the clock feeding that interface also interrupted instruction fetch. Leaving the inherited clock alone helped get through startup.

That gave me a way to reason about the update loader. I could carefully preserve the interface through every startup routine and still have to take it away on purpose when an update arrived.

I distinguish two questions here. XIP and load and run (LRUN) describe where the processor executes code. Memory-mapped mode and indirect mode describe how the XSPI controller services an access. In memory-mapped mode an ordinary load can read the NOR. Fetching instructions is one use of that mapping. Reading a table is another.

The erase and program routines used indirect commands. If the NOR was mapped, the driver first had to end mapped access. It could then enable writing, issue the operation and check the device’s status. Any client that still needed mapped reads would have to wait for the device to become ready and the mapping to be restored. If the loader itself depended on that mapping, what would execute the instruction after the mapping went away? That was reason enough to reject the arrangement. The startup failures are documented separately. I have no trace of a settings erase stopping an XIP application.

## Architecture Decision Record (ADR) for the flash write path

**Context.** I needed to save a setting while the application was running and install a downloaded image after a restart. Both writers had to operate on the device that held their own images.

**Decision.** I chose load and run for the second-stage bootloader and the application. Each executes from internal RAM. The NOR can stop serving mapped reads while either program continues to run.

**Cost.** Both images have to fit their RAM layouts alongside the data they need. I have no timing comparison for the added boot work. Startup now includes copying them and getting two transfers of control right. In exchange I can review the placement of a whole image instead of maintaining a special list of everything allowed to run during an erase.

I considered keeping XIP and putting the write routine in RAM. Imagine that the flash takes long enough for the driver to ask whether its timeout has expired. Where does the time come from? If it depends on a periodic interrupt, I need the vector, handler and everything the handler calls to be available. Masking the interrupt might stop the very clock I am counting on.

I would also check constants, compiler-generated literal pools, error reporting and the fault handler. A warm instruction cache could hide a dependency until an uncommon branch needs a refill. Those are review questions for the smaller RAM design. I have no evidence that a particular cache miss or interrupt caused the settings failure.

In hindsight, a separate settings device on an independent interface would make that one write easier. It would add hardware and leave the installer with the original problem when replacing firmware on the boot NOR. A different flash and controller combination might support reads from another bank during programming. I would need to establish that the entire read path stayed available, including the controller mapping, before relying on it.

## The first loader still uses a mapping

One detail in the working design looks odd if I use XIP as shorthand for every mapped read. Boot ROM loads the first stage into internal RAM, where it deliberately maps the NOR.

The loader reads the second-stage image through the window and copies it into RAM. The copy loop is already executing somewhere safe. Once it finishes, the loader requests that the mapping be disabled and sends reset commands to the flash through the indirect interface. The intention is to leave the device speaking a protocol the next loader can use. It then takes the new stack and entry point from the RAM image.

The second stage sets up its own access to the NOR. In a separate setup, even reading the device identifier just after a cold start gave inconsistent answers for a while. The recovery work included more conservative clock dividers and a simpler serial protocol to begin with. A later boot record included a heartbeat from the application. I would keep that cold start problem separate from an erase that fails after the application has been running.

The second stage can install a pending update, then read the application into RAM with an indirect transfer and branch through the application vectors. In the build outputs I reviewed, the link maps placed the vectors, instructions and read-only data of both stages and the application in internal RAM.

An update leaves two quite different things behind. The downloaded bytes go into a staging area on NOR. The request to install them goes into backup registers that carry information across the intended reset. The second stage clears the request after successful installation. Staging protects the installed image during download. Once the installer starts erasing its destination, an interruption is a different recovery problem.

A reporting interval takes a shorter route. The application erases and rewrites its own configuration sector while it runs. No installer needs to come along later to make that save permanent.

## The write returned success and the default came back

The interval handler changes the live value before it asks for a save. I could query the running application, see the requested interval and still know very little about the contents of the NOR.

The writer prepares a record with a format tag, version and checksum. It asks the flash driver to erase the settings sector, waits for the device to become ready and programs the record. On a later start the application begins with defaults and tries to load the record. An unreadable or invalid record leaves me looking at defaults.

In the first runtime investigation, the application already ran in RAM and used indirect access for both reads and writes. Initialization succeeded. The erase routine timed out checking readiness before it even issued the erase command.

The clue was a clock divider change near the end of initialization. The setup sequence had worked at a slower clock. By the time the caller got control back, the interface was running faster. Slowing it down around erase and program got both operations to report success. Then a hardware reset brought back the default interval.

The configuration read on that boot had returned zeros. The temporary change covered the writer and left the next boot’s reader using the faster setting. I kept the more conservative divider after initialization so it applied to both. The driver also changed how it polled status, using explicit reads with a timeout. The recorded check changed the interval, reset the hardware and recovered the chosen value.

I can point to that result without assigning a universal clock limit to the NOR or claiming to have measured the timing margin. It also explains why I would keep the read made after reset in the test even if a read immediately after programming looked fine.

The kind of reset deserves a line in the test report too. When I investigated a separate issue, the reset button brought the firmware back while a software restart went into the ROM download path. Changing the external reset pulse configuration restored flash boot. That observation says which path came back. It does not establish the waveform or implicate a particular NOR command.

## Why did an inference change the next save?

In a later build, the revealing detail was what had run just before the save. A neural accelerator had finished an inference. The processor was still executing from RAM, but the accelerator had been reading weights through a memory mapping of the same NOR.

The flash driver remembered that it had already initialized the interface for indirect access. The inference setup had changed the controller to memory-mapped mode. Finishing the computation left that mapping in place. When the settings writer arrived, the driver trusted its old ready flag, skipped initialization and attempted an erase. The erase failed.

I could now explain the failure without requiring a single overlapping read and write. The two jobs could run one after the other and still disagree about the state of the hardware.

The immediate fix asked the driver to tear down the NOR interface after inference and cleared the ready flag. The next flash operation would initialize indirect access again. That distinction mattered when I read the change. Clearing a software flag alone cannot switch a controller out of mapped mode. And a request to tear down an interface can itself fail.

There was one more question for that intermediate version. Who would put the mapping back before another inference? The inference software had its own flag that let it skip setup. I could see how the next save would get a fresh start. I could not establish the reverse trip from that fix alone.

The longer-term change removed the reason for that round trip. At startup the application reads weights indirectly from NOR into external PSRAM on a different XSPI interface. It also reads the model parameters it needs into internal RAM. In the configuration I confirmed, the accelerator reads the weights from mapped PSRAM. Saving an interval no longer requires the application to restore a NOR mapping for the next inference.

## What I still check on the way back

Moving the weights cost memory and another startup copy. It also exposed an unnecessary attempt to map NOR again after PSRAM setup had changed shared interface routing. Startup markers moved past that point when the extra mapping was removed. Further faults led to power setup repeated by the wrong stage and interrupts enabled too early. Normal startup returned after those changes. The first marker alone could never have explained the whole sequence.

I still see the update path ask inference to pause before preparing storage. Separate memory interfaces remove a particular reader from the NOR. They give me no guarantee that every operation can safely overlap.

The regression test I want starts with a save before inference and repeats it with a different interval immediately after inference. For each I would keep the erase result, compare the programmed record independently, restart and ask which record the application accepted. The earlier hardware reset check covered persistence. I have no matched set of those later runs or proof that a power cut halfway through a sector rewrite preserves the previous setting.

That is where I would end a review of this flashless design. While the setting is being written, I can account for the next instruction in RAM. After reset, I have to account for the first read from the same NOR all over again.

The small reader exercise below covers the last part of that test, deciding whether to accept a record once its bytes are available.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/10-config-reader

In this C example, you can see why clearing the ready flag alone still leaves the next save blocked after inference.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/blob/main/17-xip-load-and-run/save.c
