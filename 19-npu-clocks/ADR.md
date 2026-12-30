# What happened while the inference thread waited?

## Context

One asynchronous inference needs working SRAM and a cacheable external weight read. The ThreadX port waits indefinitely on a completion semaphore. The job must progress, raise its completion interrupt and release the waiter even if the idle policy permits ordinary Sleep.

When I hit this on my own dev kit, a CPU read of PSRAM succeeded, yet the expected completion interrupt never arrived. A version mismatch between the generator and the runtime was the first suspect. Checking the copied weights and the linked interrupt vector moved the search to the external read path. A cache initialization hook had left the accelerator cache and its RAM unprepared. Inference returned after several changes, including clock setup, controller reset and restoration of the external path. No trace established that a clock disappeared during Sleep.

## Decision Drivers

A blocked thread leaves the scheduler free to run another thread. Even a direct WFE instruction can consume an existing event immediately. Establish core state independently before correlating a failure with Sleep.

The engine and working memory can depend on different clock branches. Here the NPU uses sysc_ck and its AXISRAM working banks use sysd_ck. A cache miss also needs the cache controller, its RAM, the bus and the external interface. After progress ends, hardware completion, IRQ delivery, wake and a semaphore post each provide separate evidence.

## Considered Options

| Experiment | What stays comparable? | Cost and limits |
| --- | --- | --- |
| Poll for completion with the core awake | Job and data can stay fixed | Easy to inspect status, but polling may consume it and bypass the original IRQ path. |
| Block on the semaphore with an awake idle policy | Keeps the handler, wakeup code and scheduler path | Provides a baseline while spending idle power. Cannot exercise Sleep retention. |
| Block on the same semaphore and permit Sleep | Keeps the job and notification path | Exercises retention only with confirmed entry. Needs independent observation and a timeout source that survives Sleep. |

## Decision and rationale

Verify cache and interface initialization first. Pair the awake baseline with a run that permits Sleep and retains every required path. Keep the same job and capture hardware status before the handler acknowledges it. Check pending IRQ, core wake, handler entry and semaphore acquisition separately. Repeat after releasing and reacquiring the external interface.

## Consequences

The comparison can separate a stalled read from a lost notification. Instrumentation and a debugger may disturb idle behavior. If failures track confirmed Sleep, vary one suspected clock policy at a time and check for reversal. If completion is already pending, investigate delivery and wake first. Revisit the test whenever the port, power mode or memory path changes.
