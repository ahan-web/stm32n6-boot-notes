# The weights reached PSRAM. Why was the NPU still waiting?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![CPU readback of PSRAM weights and the separate events that distinguish a wake from NPU job completion](cover.png)

*A stalled STM32N6 inference made me separate what the CPU could read from what could bring a waiting task back.*

## A reassuring comparison

There is a moment in a memory migration when I really want to declare victory. The destination is accessible, the copy routine has returned, and the first few bytes I read back match the source. If I have spent much of the investigation trying to get external memory into a usable state, that comparison feels like the natural place to stop looking at initialization.

Moving neural network weights into PSRAM gave me a good reason to resist that feeling. In the STM32N6 case that interested me, there was evidence of a successful copy and then a wait for inference completion that went nowhere. The application could get far enough to ask for work. The expected completion interrupt was missing from the account of what happened next.

I started drawing two paths on paper. Along the first, the CPU obtains the weights from nonvolatile storage, writes them to their new home and inspects the result. Along the second, an accelerator needs access to the data, a runtime needs to launch a job, and a completion has to find its way back to software. The two paths share some resources. Their endpoints are quite different.

The question that helped me most was where my last positive observation actually ended. A readback places me at the CPU end of the first path. Even an excellent readback leaves most of the second drawing untouched. I wanted a way to walk across that drawing without having to assume that every block between the copy and the wait was already working.

## What moved besides the data

The weight file is the most obvious thing that moves when I change memory placement. Less obvious is the change to the order in which the application needs its external interfaces. Storage that used to remain available for direct reads might now be needed for a short transfer early in startup. The destination has to be ready then, and it has to remain usable later when the network runs.

That later requirement is easy to overlook in a program built from several initialization routines. A helper can prepare an interface for one operation, use it successfully and leave it in a state that suits its own caller. Another routine may reconfigure a shared resource on the way to starting the accelerator. I can read both routines separately and find each one reasonable.

In this case the details worth following included an indirect read from flash, the setup of PSRAM, and what happened to the external memory interface when the inference runtime took over. I would draw a vertical mark after every operation that can reset or reconfigure a dependency. A successful test to the left of that mark may have to be repeated on the right.

I also looked at the accelerator cache setup. The availability of the memory behind a cache, the clocks that let the block operate and the point at which reset is released are distinct concerns. The startup path had work in more than one place to prepare those resources and bring the external interface back into use. I needed to see the order of those actions together.

This is why a description such as "the cache is enabled" leaves me wanting a little more detail. I want to know which cache, which owner performed the setup, what was already accessible at the time and which later routine might have changed that state. A cache maintenance operation associated with the CPU copy answers only part of that list.

## How much can a prefix tell me?

I like a short comparison as a bring-up tool. It can expose a missing transfer or an obviously wrong starting location, and it gives me something small enough to inspect while there are still many unknowns. The copy path I reviewed included cache maintenance and a comparison near the beginning of the weights. I would keep that observation, with its scope attached.

Consider an invented failure where the last part of a transfer is skipped. The beginning will still match. I could spend a long time studying the wait path before discovering that the job never had a complete input. A comparison over the intended extent would give me a much better reason to move on. It would still be a comparison made through a particular view of memory.

For the next test I would ask whether the compiled network expects the same placement and extent, and whether the consumer can access that region when the job starts. If I have a known working job that avoids the new memory path, I can use it as a control for submission and completion. Its success would narrow the search while leaving the new path very much in question.

Another useful comparison would keep the data and job fixed and change just the point at which I verify the destination. I would inspect it once after the transfer and again after runtime initialization. A difference would give me a small interval to investigate. Agreement would send me back to the consumer side with a better account of the CPU view.

## What exactly woke the waiter?

Once I get to the wait itself, I want to separate the act of sleeping from the predicate that lets software leave the wait. A processor can wake for a reason unrelated to the job I care about. If I treat that wake as success, I have exchanged a visible hang for a much quieter way to consume an unfinished output.

I prefer to write down what identifies completion before I start the job. Who prepares the route for the event? Where does the handler leave evidence that the runtime will examine? Can a very short job finish between launch and the first check? If it can, clearing old state after launch could remove the only observation I was hoping to make.

There is an opposite problem when old state survives into a new request. A completion from a previous job can make a broken launch appear remarkably quick. In a design with several jobs in flight I would want a way to associate each completion with a submission. For a single job I can simplify the experiment by establishing a clean starting state and recording the sequence.

A bounded observation period is valuable even if the eventual runtime policy is more complicated. At the end of that period I want a snapshot of what happened before I attempt recovery. A timeout tells me that the expected observation was absent by my deadline. It cannot tell me on its own whether the accelerator failed to finish or software missed the evidence.

## A trace I can disagree with

I built a small C replay to make these distinctions easy to challenge. Each row is a sequence of invented events. Memory readiness has to precede a successful copy. By the time a job starts I require that copy, cache readiness and a route for completion. I can move the cache event earlier without changing the result as long as the dependencies still hold.

The row I find most useful puts the route immediately after the start. If I scanned the row for a checklist of things that eventually happened, it would look fine. The replay rejects it at the point of submission. I want the route ready even for a job that finishes before software takes its next step. This is a deliberate rule of the exercise.

Two other rows let me compare a wake with a job completion. Both contain a valid start and a wake. One runs out of observations there. The other supplies a separate completion and passes. The end of a row stands in for a deadline, so the program can test the distinction without pretending to measure any elapsed time.

There is a limit to what I can learn from this arrangement. I supplied the meanings of the events myself. If I label a register write as cache readiness without checking whether the block became usable, the replay will accept my optimistic label. The hard work on a target is choosing observations that deserve the names I gave them.

## The comparison I still owe the migration

The account of the original wait includes a recovery and the subsequent use of inference results. That matters to me because it extends the evidence past the copy and into the application. I would be careful about attributing the entire recovery to a single initialization change when several dependencies were addressed along the way. Isolating one cause would require a controlled comparison.

There is another temptation here. The reason to move weights often has something to do with performance. It is easy to look at two configured memory clocks and start estimating how much faster the network must have become. The time I care about also includes the access pattern of the job, the cache behavior, any setup that repeats and the return of a usable result.

I would measure the cost of the initial copy separately from repeated inference, keep the network and input fixed, and record where each interval starts and ends. I would also compare the outputs before celebrating a change in timing. The trace exercise supplies none of those measurements. It gives me a way to decide when a timing experiment would finally make sense.

If I could add just one line to the original copy message, I would leave space for the identity of the job whose completion was observed afterwards. Seeing the first comparison succeed would still be encouraging. Seeing that second line filled in would tell me that I had followed the weights all the way to a consumer that could answer.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/08-psram-completion
