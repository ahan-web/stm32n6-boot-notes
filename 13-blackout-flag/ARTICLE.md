# Why I would count samples and let blackout notices merge

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A full two-slot FIFO rejects a sample while three blackout edges set one pending flag](cover.png)

*A full queue in a ThreadX application led me to ask which messages need a history and which ones need a single pending bit.*

## Three edges while the consumer is busy

Here is a question I like to ask before choosing a queue depth. Suppose the consumer gets no time to run while three things happen. When it finally runs, what information should still be there? I can get two very different answers from the same application, even when both producers are trying to tell another thread that something important has happened.

For a stream of sensor measurements I want the three values, their order and usually an indication of when each was captured. If the middle one is missing, I would like to know about the gap. A downstream window may still contain the expected number of entries while representing a different piece of history from the one I intended.

For a blackout indication I might need a much smaller fact. At least one indication occurred since the reporting thread last checked. If that is the entire contract, three indications can leave exactly the same state as one. I have deliberately given up the ability to reconstruct the sequence. I would like that choice to be visible before anyone starts counting reports.

While following a ThreadX application on STM32N6, I found both kinds of communication in close proximity. There was a path for measurements going to inference and a separate pending indication associated with a power event. A report could travel through a queue later on. Looking only at that later queue made it easy to misunderstand what had accumulated by the time the reporting work began.

## Where a measurement waits

I picture a sample queue as a short section of a recording. Each accepted entry takes a place in the order. The consumer can fall behind and still see the original sequence for a while. The amount of history I can preserve depends on how the producer and consumer run relative to each other and what happens when the available places run out.

The choice I made for a small host program was to keep the older entries and reject a new one when the queue is full. It is easy to test because I can predict exactly which values the consumer should receive. It is also a choice with a cost. Under sustained pressure the consumer keeps working through older information while more recent observations are lost.

Rejecting a new entry protects the old ones only if the producer can't overwrite them while they wait. Suppose the queue carries pointers and the values live in a pool that the producer reuses in rotation. The producer fills the next slot before asking the queue for space, and the pool has no more slots than the queue. A rejected value may then already have overwritten the oldest one still waiting. The drop counter would look perfectly correct. I would reserve a free pool slot first or copy the value into the queue, as the host program does.

I could drop the oldest entry instead. That might suit a display whose owner wants to see the most recent state. For a windowed algorithm I would then need to decide whether the new history is continuous enough to use. If a sample disappears without leaving any indication of the gap, the consumer can mistake two distant measurements for neighbors.

Blocking the producer is a third option when the producer can afford to wait. I would look closely at what else that producer is responsible for. A thread that also polls other instruments can change their sampling schedule when it waits for queue space. The apparent improvement in queue loss might come from collecting fewer observations in the first place.

This is why I would measure attempted production, accepted entries, rejected entries and consumption separately, along with the age of an entry when work begins. Matching totals for accepted and consumed entries at the end of a run can conceal a period when every decision was based on old data.

## The meaning of a set bit

The blackout path poses a different question. An interrupt can leave a small pending indication for a thread that knows how to prepare a report. If the indication is already pending when another edge arrives, setting it again leaves the same value. The thread can learn that work is waiting. It cannot count how many times someone tried to give it that work.

That behavior can be helpful when several edges correspond to one underlying episode and the consumer only needs to start one response. I would be careful about going any further with that interpretation. Two separate episodes can also merge if the consumer does not run between them. The bit has no knowledge of what caused the edges or how far apart they were.

If I wanted to count transitions I would consider a counter with a defined saturation policy. If I wanted to reconstruct when they occurred, I would need somewhere to put timestamps and perhaps additional context. At that point I am back to a finite collection of records and the question of what happens when it fills. The extra information has to live somewhere.

It is tempting to choose the richer representation just in case. I prefer to start with the action the consumer can actually take. If it can only initiate one report for any pending indication, a long list of indistinguishable requests can cost time without improving the report. If the report is supposed to describe a sequence of outages, a single bit has already discarded essential evidence.

## The interval between looking and clearing

A pending indication sounds almost too simple to get wrong. I can read it, decide there is work to do and clear it. Now imagine another edge arriving after the read but before the clear. Depending on how I define the handoff, I may have just erased the first indication of a new interval.

I would define a single point at which the consumer takes the pending state. Everything before that point can merge into the work just taken. Everything after it should be eligible to start another piece of work. On a target I need a synchronization mechanism that gives those words a precise implementation across the interrupt and thread contexts.

Moving the clear to the end of report construction changes the interval dramatically. An indication that arrives while I am formatting a message may be swallowed by that late clear. Taking the state before I begin the longer work lets another indication accumulate while I am busy. It also leaves me with a decision if the current report cannot be queued.

Should I restore the pending indication after a failed enqueue? That can be useful if retrying still makes sense, but I need to avoid a tight loop that takes time away from the consumer responsible for freeing queue space. I also need to think about what a new edge means while the earlier report is being retried. A bit alone cannot distinguish those histories.

## A queue downstream of the flag

The path that prompted this exercise included a handoff from the power event to reporting work and then a path for report packets toward the network. I find it useful to draw those as separate storage decisions. One pending condition can result in a packet. The packet may need a place in a queue of its own before a communication thread can do anything with it.

The capacity of that later queue tells me how many of its entries can wait under its own rules. It tells me very little about how many physical transitions the application observed before constructing them. A larger packet queue cannot recover the number of edges that merged at the first handoff.

There is an even more important boundary at the end of the path. The device may have very little opportunity to finish work after a loss of power is detected. I would need to observe the available operating interval, the scheduling of the report, the state of the connection and the receiving side before I could describe how often a report arrives.

A local flag set successfully is useful evidence about the first handoff. A packet accepted by a queue is useful evidence about another. I would keep a separate place in the test record for a report observed by the receiver. Without that observation I would leave the delivery outcome open, however convincing the local messages looked.

## Run the smallest disagreement

I wrote a host example with just two sample slots. I fill both, try a third value and expect an explicit rejection. While the sample queue is still full I set the pending indication three times. The first take must succeed and the next one must find nothing. Then I remove the oldest sample and reuse the space for a new value.

I set the indication again after that first take. This time I expect another notice. Finally I drain the samples and compare their values with the exact sequence I intended to preserve. The rejected value should never appear, and taking either notice should have no effect on the order of the samples.

This is a sequential experiment. It uses ordinary C operations and makes no attempt to reproduce a ThreadX scheduling decision or an interrupt arriving during a clear. Its value to me is that I can state the expected behavior of the two channels before choosing the synchronization primitives that will have to implement it.

For the next test on a target I would deliberately delay the reporting consumer, generate a known sequence of indications under controlled conditions and observe the handoff at each stage that remains available. I would also repeat the sample test while the reporting path is busy. Separate storage does not buy separate processor time.

When I come back to the three events at the beginning, I want to hear three values from the sample consumer and one pending condition from the reporting consumer, assuming sufficient sample space. If somebody needs three individual blackout reports, that is a useful discovery to make during design. It changes the very first handoff, long before the network gets involved.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/13-blackout-flag
