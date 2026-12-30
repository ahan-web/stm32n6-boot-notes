# My STM32N6 inference was waiting. Had the CPU actually gone to sleep?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Clock paths for NPU and SRAM, an external weight read, and the interrupt and semaphore that return control to the waiting task](cover.png)

*Three letters in the runtime led me from an RTOS semaphore to the clocks that have to survive a quiet interval on the Cortex-M55.*

## The task that stopped taking work

On my own dev kit, one of the more useful signs of trouble came from a queue upstream of inference. It was filling up. Work was still arriving, but the task responsible for taking it off the queue had stopped coming back for more.

By then the first inference had reached a wait for completion. The CPU had already read back the beginning of the weights in external PSRAM. The expected interrupt had failed to arrive. Eventually the system reset and arrived at the same wait again.

The runtime used the name WFE for the wait. On an Arm processor those letters usually send me looking for a Wait For Event instruction. ST also has a very specific warning about asynchronous inference on the STM32N6. If the core enters a low-power state and a clock needed by the accelerator is gated, the job may never produce the event that software is waiting for.

It was an appealing explanation. It even accounted for why the problem might turn up at the first real job, after so much initialization had succeeded. Before opening the clock configuration, I decided to find the instruction.

## Where the name WFE took me

The network runtime can return control to its caller with an indication that it needs to wait. The caller then uses the wait operation supplied by the operating system adaptation layer. There are several implementations of that operation. Which one I get depends on the build.

I checked the build options for the application I wrote. It ran the asynchronous runtime with a ThreadX port. Following the wait through that port led to a semaphore acquisition with an indefinite timeout. The inference thread could block there, leaving the scheduler free to run another ready thread.

That gave the full queue a second use as evidence. There had been other activity while the consumer was absent. It still left room for the processor to have spent time idle between bursts of work. To find out whether the core slept during a particular accelerator request I would need to follow the idle policy and observe entry into the relevant power state.

A bare metal implementation can take a shorter route and execute WFE directly. Even there, an event already recorded by the core can let the instruction return immediately. An event from a different source can wake the core while the job is still running. I want the software that comes back from a wait to check the completion condition for the work it submitted.

https://www.st.com/resource/en/programming_manual/pm0273-stm32-cortexm55-mcus-programming-manual-stmicroelectronics.pdf#page=396

## What the NPU needs after the CPU leaves

Consider a job that is partway through reading weights from PSRAM when the last runnable thread goes idle. The working data is in internal SRAM. There is a cache on the accelerator's path to external memory. For this example, suppose the power policy allows the core to enter Sleep while the job is outstanding.

The NPU takes its clock from sysc_ck. The memories used as NPU RAM, AXISRAM3 through AXISRAM6, take theirs from sysd_ck. The clock tree allows those signals to come from different paths. I can finish checking the source and divider for the compute engine and still have another clock to account for before it can read its working data.

Now follow a request that misses in CACHEAXI. The cache controller and its data RAM need to be operational. The transaction also needs the interconnect and the external memory path, including the XSPI controller serving the PSRAM and any interface routing the configuration uses. If I tested only a job whose accesses happened to hit in cache, I might have very little evidence about that part of the route.

The return journey deserves its own check. Once the hardware has finished the relevant work, the interrupt must be able to reach the core under the selected wake policy. The handler has to service the right source and signal the waiting software. A job can make it all the way to a hardware completion indication while the application continues to wait.

ST lists the clock dependencies under the inference guidance in its project guide. I use that warning to plan a test whenever I change the idle policy.

https://dev.st.com/edge-ai-docs/st-edge-ai-core/4.0.1/en/docs/user-manual/core-neural-art-stm32n6-projects.html

## What I look for in the reset and clock controller

For each resource I first look at how it becomes usable while the CPU is running. Is the memory out of shutdown? Has the peripheral been released from reset? Is its selected clock source available? Then I look at what the reset and clock controller, or RCC, is configured to do with that resource in Sleep.

The NPU has a specific Sleep enable control in RCC. For a Sleep test I would check the NPU low-power enable bit alongside its normal enable. If the first is clear while the second is set, the run configuration can be perfectly adequate until the processor enters Sleep. I also check the controls that apply to the memories, the bus path, the cache and the external interface in the selected mode. Some dependencies are shared. I trace each one back far enough to find out whether its source remains available.

The distinction matters when choosing where to take a snapshot. A dump after startup can look fine. A peripheral cleanup routine might run between jobs and change the state I care about. A dump after a wake can miss a temporary change too. I would record the requested policy immediately before entry and look for independent evidence of what remained active during the interval.

I keep Sleep and deeper modes separate in the test plan. An enable that retains a peripheral clock in Sleep gives me no assurance that a deeper transition preserves its source, its state or the contents of a memory.

https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf#page=426

https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf#page=606

## What changed on the system that recovered

When I first looked at the failure, I suspected the tools. The generator, its runtime and the location of the weights had all changed together, and a mismatch between versions looked like the best explanation. I started with what I could check and narrowed it down. PSRAM held data at the start of the weights. The vector table in the linked image pointed to the runtime's interrupt handler. I found a typo in the startup file too, but the table already held the runtime's own handler, so I ruled the typo out. Next I looked at the route between the accelerator and the weights. The network expected cacheable weights in PSRAM. The cache initialization path had reached a hook whose default implementation did no work. The setup for the accelerator cache and its RAM was missing before the first job.

The correction enabled the memory clock for the cache RAM, supplied the controller clock, set up its Sleep behavior and reset the controller before use. The external interface setup also had to account for a path that cleanup could disable between uses. A first launch and a launch after tearing down that interface exercise different parts of the code.

After the corrections, the inference call returned, the application used its results and the queue was being serviced again. Those observations tell me considerably more than a message printed immediately before the wait.

They still leave a gap in the causal story. The initialization work changed several things together. I have no observation of a specific clock disappearing when the core entered Sleep during the failed job. I would describe missing cache setup as the defect I found and Sleep gating as a separate risk identified by ST.

## A comparison that could change my mind

My starting point would be a known working initialization and a single outstanding job. The same network, weights, input, clock sources, cache setup and interrupt routing stay in place throughout the comparison. One piece of instrumentation needs special attention. Will the timeout source keep running in the mode under test? A timeout driven by the same clock being investigated could leave me with two silent devices.

For the first run I would keep the core awake through the idle policy and let the inference thread block on the usual semaphore. The interrupt handler and the wakeup code would stay in place. Replacing the whole wait with a loop that polls and clears a hardware flag would change the completion mechanism at the very moment I wanted to compare it.

The second run allows ordinary Sleep, with the required clocks configured to remain available. Did the core actually enter Sleep while work was outstanding? An idle hook records an intention to sleep. A suitable power state trace can give me stronger evidence, provided I check whether attaching the debugger changes the behavior. Where the hardware exposes a relevant clock signal, I can also look for a gap in that signal during the same interval.

If the failure follows Sleep, the next step is to compare the effective RCC settings with the documented requirements. A discrepancy gives me a specific test. Does correcting that one setting restore completion under the same Sleep policy? Does the symptom return when I restore the original condition in a controlled run? A failure during an interval with the core awake calls for a different explanation.

## Distinguishing a late result from a lost notification

For each submission I want a record that survives the timeout. It should give me the last available indication of accelerator progress, the completion or error status, whether the interrupt became pending, whether the handler ran and whether the waiting thread acquired its semaphore. The handler may clear some of that evidence, so it needs to capture the relevant value before acknowledging the interrupt. If a domain becomes inaccessible during Sleep, I leave that observation open unless I have an independent way to make it.

Suppose the hardware has reported completion and I can see the handler run. I would follow the semaphore and the scheduler next. If completion is pending with no handler entry, I would check masking, routing and the wake configuration. If progress stops at a memory request only during verified Sleep, the clock and memory path move up the list. A missing interrupt on its own leaves all three possibilities open.

I would finish by repeating the comparison after a full release and reacquisition of the external interface. That is where a dependency left enabled by startup can quietly disappear. I have no timing or power measurements for these proposed runs.

If I had room for just one more observation alongside the original wait, I would choose the hardware completion state for that job. It would tell me which half of the investigation to pursue while the queue was still filling.

This C example shows how a thread can stay blocked even after the accelerator finishes and its interrupt handler runs.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/blob/main/19-npu-clocks/completion.c
