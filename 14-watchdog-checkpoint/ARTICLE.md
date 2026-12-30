# What can the next boot tell me about a watchdog reset?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Checking reset cause, session and checkpoint integrity to identify the last recorded sample without inferring the cause](cover.png)

*I wanted a retained checkpoint to help locate the last observed progress without making a silent worker look healthy.*

## An entry in the wrong tense

There is a small change I would make to many watchdog messages. If a record says that the system was sending a report when it stopped, I would ask what was actually written down. Perhaps the last successful write said that a sample was ready. Perhaps the next planned write would have followed the send. Quite a lot can happen in between.

I find the past tense useful here. The system recorded a sample. I can point to evidence for that sentence. To say that it stopped inside the send routine I need something else. It could have been interrupted before the call, during the call, after a successful return or even during the attempt to record the next milestone.

That distinction became important to me while looking at watchdog diagnostics across a reset on STM32N6. The application that knew what it was doing might be in poor shape by the time a problem became visible. A later boot could have a much better opportunity to describe what survived. It would also be looking at evidence produced by another execution of the program.

I wanted to separate three questions. What brought the device back through reset? What was the last piece of progress I could recover from the previous run? Which parts of the application had to make progress for the watchdog to keep being serviced? A useful answer to one of those questions can coexist with a serious gap in another.

## Choosing milestones that survive interpretation

I like checkpoints at the ends of operations with a clear meaning to a reader. A sample became available. A local handoff succeeded. A report left a particular component. If I use a word like sent, I want to specify whether it means accepted by a local queue, handed to a transport or acknowledged by a receiver. The name has to survive a conversation with someone who was never inside the function.

For a small program I can keep a single last milestone. It is cheap to update and easy to retrieve. I used one while debugging an inference that stopped after I moved the weights. The value left in a backup register said that software had reached the wait for completion. The interrupt handler was supposed to write a different value. If it had run, it would have replaced the one I found, so the missing mark told me as much as the one that survived. That reasoning depends on nothing else writing to the register in the meantime. If several workers share one location, a healthy worker can erase the last interesting observation from the one that stopped.

One alternative is to keep a checkpoint for each worker. I gain a much better view of their relative progress, especially if I can attach a common notion of time. I also need a way to decide which records belong together after a reset and what to do when only some of them were updated. The storage cost is only part of the decision.

A small rolling history would give me an order of events. I would consider it if a single milestone repeatedly left too wide an interval to investigate. I would first ask how to recognize the newest complete entry after an interruption and whether maintaining the history changes the timing of the path I am trying to study.

In the exercise I kept the single record and limited the story to one sequence of work. That lets me test the interpretation of the record independently of the harder problem of merging several histories. I can still illustrate the gap between the last milestone and the cause of a reset.

## The next reader has a job to do

My first input to the reader is an observation of the reset cause. I want to capture that while it is still available and before another part of startup has a chance to change the evidence. A retained milestone is a separate input. It can remain perfectly readable after an ordinary restart, so I would hesitate to use its mere presence to identify a watchdog event.

The next question is whether the record belongs to the execution that just ended. Imagine a run that writes a complete record and then restarts normally. The next run gets into trouble before it has initialized its own checkpoint. A reader that accepts any intact record will produce a very specific account of the wrong run.

For the host program I gave the reader an expected previous session and put a session number in each record. I also supplied a verdict about whether the record was intact. A stale record and an interrupted write both lead to a watchdog report with no usable milestone. I would keep more detail about those rejection reasons in an investigation where retention itself was suspect.

Producing that integrity verdict on a target is its own piece of work. What can be written as one operation? Which storage remains available under the reset sources I care about? When does the new session become visible relative to the rest of its record? I would want tests that interrupt the update at several points and examine exactly what the next reader accepts.

I would also arrange the order of startup so the old record is retrieved before the new run starts announcing its own progress in the same place. A very diligent startup routine can erase useful evidence simply by reaching its first checkpoint too soon. Keeping the old observation long enough to report it is part of the design.

## The worker that can disappear quietly

The part of a watchdog design I now read most carefully is the condition for servicing it. A list of named channels looks encouraging. I still need to see which channels are required, what each one has to do to qualify and how the program decides that an earlier sign of life has become too old.

In the configuration that prompted this example, the required set I could establish was limited to a supervisory channel. There was work to recover diagnostic information on a later boot. I could use that to reason about a supervised failure. I could see no basis for extending that conclusion to every worker in the application.

I put two bits in the companion program. One stands for the supervisor and the other for a worker. With only the supervisor required, a report from the supervisor alone is sufficient for eligibility. A report from the worker alone is insufficient. This tiny comparison is the part of the example I would show first in a review of coverage.

Suppose the worker stops accepting new samples while the supervisor continues to run on schedule. Under that simple policy the device may never reset because of the missing samples. No improvement to the retained checkpoint reader will produce a diagnosis on a next boot that never happens. I have to decide whether worker progress belongs in the service condition.

Adding the worker has a cost. If it normally spends long periods waiting for input, a requirement to complete a new sample every interval could force resets during perfectly ordinary inactivity. I would want to define useful progress for the waiting state as carefully as for the busy state. Otherwise I have made the watchdog sensitive to traffic that the device cannot control.

## What to try before the deadline

There is another design decision around the final opportunity to do work before reset. The implementation I examined included preparation of external storage for restart in an early warning path. I can understand the motivation. A loader that needs the storage on the next boot may encounter a very different starting condition after an interrupted application operation.

I would keep that path small and investigate what resources it depends on. If the original stall involves the same interface or a lock held by the interrupted context, a lengthy recovery attempt can use up the remaining opportunity without leaving a useful record. I would prefer to have the ordinary progress checkpoints available even if the final warning never completes.

The order of evidence matters again. A checkpoint written during normal work can tell me what was last completed. A mark written by the warning handler can tell me that the handler ran. If the latter overwrites the former, I may have traded a useful clue about the original problem for a very predictable last event.

## Testing the reader separately

The C program feeds the reader an ordinary restart, a missing record, a damaged record, a record from an older session and several usable milestones. It checks the classification of each and then runs the two eligibility comparisons. I can change the required set and see which expectation needs to change without touching a watchdog peripheral.

On a target I would plan separate runs for a supervisor that stops progressing and a worker that stops while the supervisor continues. I would record the expected outcome for each under the actual required set. I would also check that the diagnostic code I am reading is present in the image being exercised. A source change and a successful observation from a different build can make a misleading pair.

There is no elapsed time in my host program. It gives me no measurement of a watchdog interval, no evidence about retention across a power interruption and no proof that every thread can trigger recovery. Those are different experiments with different observers.

What I would like to read on the next boot is a short account with a precise ending. The reset indication was observed. A record from the preceding run passed the checks. The last milestone it contained was the completion of a sample. I can start investigating from there without having to undo a guess about which instruction was executing when progress stopped.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/14-watchdog-checkpoint
