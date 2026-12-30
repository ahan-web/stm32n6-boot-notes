# Did the application fault, or did this boot go straight to ROM DFU?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![An early application fault on the fourth attempt and ROM DFU on the fifth are separated by a reset](cover.png)

*I found a reset boundary more useful than a longer startup log when sorting out two kinds of silence on STM32N6.*

## The first line I wish I had

When an application disappears after a software reset, my instinct is to put a message a little earlier in startup. I can move that message ahead of the scheduler, then ahead of peripheral setup, and eventually get close enough to the entry point that printing anything becomes a project of its own. Every time the message fails to appear, I learn surprisingly little.

For the two STM32N6 startup problems I was trying to understand, there was a more useful first question. Did this attempt ever reach a place where the application could leave a message? In one investigation the interesting observation was an unexpected visit to the ROM firmware download path after a reset. In another, the application had already taken control and encountered a fault very early.

Both can end with an empty application console. They ask for different experiments. On one path I want to know what the device selected as it came out of reset. On the other I want to reconstruct what was still active when application startup began. Moving my print statement earlier helps only if execution passes it and the output path works.

The distinction sounds simple until I put a retained fault record next to a current USB observation. I can have a perfectly good reason to believe an application faulted and a perfectly good reason to believe the device is in ROM now. I need to put a reset between those statements before I try to reconcile them.

## Give every observation a home

I use the word attempt for the interval that begins with one reset and ends at the next. For a paper exercise I give each interval a small positive number. I write down who made each observation and whether it describes the current interval or something recovered from an earlier one. This is a bookkeeping convention I can use even when the firmware has no counter of its own.

Imagine that the fourth attempt reaches the application and faults before the normal entry message. A handler leaves a short record and requests a reset. During the fifth attempt an independent observer identifies the ROM download path. If I read the old record later and attach it to the fifth row, I have manufactured a contradiction from two useful observations.

There is an even quieter mistake. Suppose the sixth attempt produces no evidence at all and the record from the fourth is still available. It is tempting to call this a recurring fault because the record has exactly the same contents. I would first ask whether anybody saw a new write. A record that survived two resets is good evidence of retention.

That is why I prefer to carry the origin of a record alongside its contents. When that is impractical, a disciplined capture procedure can still help. I can record what was present before a test, which reset I requested, what the host observed during that attempt and when a later stage first had a chance to read the retained data. Any remaining ambiguity belongs in the result.

## What I want from the ROM side

Seeing a USB device come and go can be useful, but the interface name alone needs context. A loader supplied with an application can expose a firmware download interface too. I want a positive way to identify the path under test and a clear account of whether the normal loader left any independent sign of entry. A missing application banner is a poor substitute for either.

When a software restart kept ending up in ROM, the reset button gave me a control. With the same image, the button returned to flash. I first suspected a peripheral on the way down, so I shut down USB and the serial ports before restarting. Nothing changed. A different kind of internal reset gave the same result. So did a watchdog reset, once I fixed a wait loop that had left the device hanging instead. I considered driving the boot pin from software and left it out because it would tie the firmware to one board's wiring. Extending the external reset pulse brought flash boot back, and I routed every restart through one function.

I still have no capture of the reset and boot selection signals together. A comment describing a minimum interval can tell me why someone chose a setting. It cannot show me what a signal did on a particular board. If my explanation depends on the relation between those two signals, I want them on the same time base.

Until then I can report the recovery and leave the electrical explanation open. I would also keep every restart source in the test. A test that only used the reset button would have passed the whole time. The distinction matters when the next board behaves differently.

## What I want from the application side

Once I have evidence that the application ran, the handoff becomes much more interesting. I try to list the services that startup silently assumes are quiet. An external memory interface may already have been configured by a previous stage. A power control routine may be about to repeat work that has already happened. A periodic interrupt may be closer to firing than the application expects.

I would start with the earliest handler that could run. Which vector would be used at that instant? What state does the handler touch? When does the application initialize that state? An interrupt that is perfectly ordinary once the scheduler is running can be a very effective way of entering code before its assumptions hold.

I ran into several of those assumptions in one investigation. Each fix moved the last marker instead of ending the fault. I removed an unnecessary return to mapped flash and the next run stopped later. I removed a power setup that belonged to an earlier stage and it stopped later again. The flash reset sequence I had suspected ran to completion. The last stop was in the operating system port, which enabled interrupts before the scheduler was ready. My first edit there changed nothing because I had edited the section for a different compiler. For each operation I now want a named stage responsible for it and an explicit condition under which another stage may repeat it.

On the diagnostic side, a small fault record can preserve where execution was interrupted and something about how control would have returned. I would rather give the next viable stage a chance to interpret that record than demand formatted output from a failing context. Even a minimal capture depends on having a usable place to write and enough trustworthy state to know what I am saving.

If I cannot establish that the saved frame is credible, I would keep the diagnosis correspondingly narrow. A plausible instruction location is a lead for inspecting the matching build. It does not by itself explain which earlier operation left the system vulnerable. An apparently innocent access can be the first place a much older handoff mistake becomes visible.

## A deliberately uncomfortable result

I made a tiny C classifier with an outcome I wish more diagnostic tools would offer. It can say that the evidence conflicts. I gave it a strict assumption for the exercise. Within one attempt, a positively identified direct ROM boot and application entry are mutually exclusive. A fresh early application fault counts as evidence of entry even if the usual marker never appeared.

That rule lets me test a few things cheaply. A fresh fault with no banner is still a fault. The same record beside a ROM observation from the next attempt leaves that attempt classified as ROM. Silence beside an old record stays unknown. If I deliberately put the ROM observation and the fresh fault in the same row, the program asks me to revisit the evidence.

In a real design I would revisit the rule as well. If application code can deliberately transfer control to a ROM service without another reset, the two observations might belong together. I would need a transition for that path and probably an additional marker before the transfer. The point of making the assumption visible is that I can change it when the actual boot design demands more states.

There is no hardware discovery hiding in the program. I supply the ROM identification and the origin of the fault as inputs. That puts the burden of establishing both observations exactly where I want it, in the capture procedure. The classifier tests what I am willing to conclude once I have them.

## Planning the next reset

Before a reproduction run I would prepare two places to look for evidence. One is outside the application and follows the selected boot path. The other survives long enough for a later stage to retrieve an early application failure. I would verify each with a known case before relying on silence from either one. A broken observer can otherwise make the cleanest looking test in the notebook.

I would also decide in advance what to do if the next attempt enters ROM and never runs the stage that normally prints the fault record. That delay in reading the record could span another reset. If the retrieval time is all I save, I will have lost the very distinction I set out to make.

For a suspected startup race I would change one handoff condition at a time and keep the same attempt log. For a reset selection problem I would keep the application image fixed and concentrate on the transition into boot. A return to a visible application is welcome in both investigations, but I would describe the evidence for recovery separately from the evidence for cause.

I still like an early startup message. I just give it a more modest job now. It tells me that a particular attempt reached a particular place with enough working infrastructure to speak. When that line is missing, the first thing I reach for is the boundary of the attempt that should have produced it.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/09-boot-evidence
