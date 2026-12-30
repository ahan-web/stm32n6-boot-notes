# The TCP batch arrived twice. Which time belongs to the samples?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Mapping sample ticks to UTC and appending the same TCP batch twice after a lost acknowledgement](cover.png)

*I used a lost acknowledgement to test what a sensor can say about capture time and what a sender knows about storage.*

## Two identical rows and one uncomfortable question

Suppose I find two rows in a collection of sensor data. The values agree, the timestamps agree and the rows arrived in different transfers. I could be looking at a perfectly ordinary retry. I could also be looking at two measurements that happened to be equal within the resolution of the clock. Deleting one is a surprisingly strong claim about how those rows were produced.

I started thinking about this while following a path from a local tick counter on STM32N6 to batches sent over TCP. The application needed an estimate of time that another machine could understand. It also needed to know when it could release observations from a local buffer. Both decisions involved messages from a server, which made it tempting to discuss them as one successful exchange.

I find it easier to begin with a measurement that has never left the device. It already has a place in the order of acquisition. It may have a perfectly useful local capture tick. Whether I can place it on a UTC timeline depends on what I know about the clock. Whether the server has stored it depends on an entirely different history.

A retry is a good way to pull those histories apart. The transmission happens at a new time. The application may have received a better estimate of the clock in the meantime. The measurement itself still happened once, at the same instant it did before the first attempt. I would like to preserve that distinction all the way to the stored row.

## Putting a reference beside a tick

In a small example I use a pair of numbers as an anchor. One is a reading of the local millisecond counter. The other is a synthetic UTC millisecond value associated with that reading. For a later observation in the same short interval I take the difference between its tick and the anchor tick and add that difference to the UTC value.

I chose tiny values so the arithmetic fits in my head. The local reference is eighty and its time value is nine hundred. Two observations at eighty two and eighty nine become nine hundred and two and nine hundred and nine. If I wait before sending the batch, the separation between the observations stays exactly where I put it.

Stamping both rows with the time of transmission would be much easier. I could look at the clock once as I prepare a packet and save myself some per sample bookkeeping. I would also have erased the spacing that someone studying the signal may care about most. A busy communication thread could then appear to change the behavior of a sensor.

My first design left the clock on the server. The device sent local ticks, and the server worked backwards from the moment a batch arrived. It kept the device simple and treated the trip as if it took no time. I moved the conversion to the device, so that each sample carries its own time before it leaves. The device asks for a new reference after every reconnection and holds back batches until it has one. Samples collected before that point can still be mapped, provided the counter hasn't restarted or wrapped.

My example takes the conservative shortcut of declining an earlier tick. I limited it to one short session without wraparound. A real counter can wrap, restart or change its relationship to elapsed time. Treating every numerically smaller tick as an older observation would be a poor general rule. I would want the session and the range of valid differences to be part of the mapping.

## The timestamp can change on a retry

Imagine that I retain only local ticks in the queue. I serialize a batch using one clock reference, send it and wait for a reply. During the wait I obtain another reference that shifts my estimate slightly. When I build the retry from the original ticks, I could give the same measurements slightly different UTC timestamps.

This is a thought experiment, but it affects how I would design the receiver. If I use the timestamp as the entire identity of a row, a clock correction can defeat my duplicate check. The opposite mistake is possible too. Two genuine observations that share a coarse timestamp may be collapsed into one. A time estimate is doing an awkward second job.

I would consider freezing the representation of a pending batch through its retries. That makes it much easier to explain why two attempts should be equivalent. It costs memory or requires a way to reproduce the original mapping. I would still give the batch an identity independent of its timestamps, especially if a later correction to stored time is a legitimate operation.

On the receiving side I would keep the UTC interpretation clear and make local time a deliberate conversion for storage or display. If I put a row into a file grouped by a local calendar day, the day boundary belongs to that convention. I once found a file whose times looked hours out. The strings were UTC and carried no offset, and I was reading them as local time. I changed the stored value to local time with an explicit offset and kept the old column name for compatibility.

## What did the acknowledgement acknowledge?

The sender I examined could keep a count of observations waiting for an application response and consume that count when it recognized the acknowledgement type. That is a useful starting point for asking what the two ends believe happened. I would look for independent evidence before assuming that the sender had compared its count with the number of rows actually committed by the receiver.

A count helps only if somebody reads it. Imagine a receiver that answers with a count of zero when it can't open its file, and a sender that releases its batch on any reply of the right type. Each choice looks harmless in its own source file. Together they let a failed write clear the only remaining copy.

In my own exercise I made a stronger rule. A receipt has to name the outstanding batch and agree with the pending count. A receipt for a different batch leaves the sender alone. So does a partial count or a count of zero. Once a matching receipt has released the batch, another copy of the same receipt cannot release it again.

This works neatly with one outstanding batch. It gets more complicated if several can be in flight or if identifiers can be reused across restarts. I would need a definition of how long an old receipt can remain relevant and a way to keep it from matching a new use of the same number. An identifier is only as useful as its lifetime.

Even a receipt that matches every field I expect has a meaning defined by the receiver. Did it parse the rows, put them into a volatile queue, append them to a file or finish a durable transaction? I would want the protocol to say which operation makes a receipt eligible to send. A transport connection cannot settle that application decision for me.

## Lose the reply after the append

The shortest test I could think of starts with two pending rows. I let a naive receiver append both and lose its reply. The sender still has two pending rows, exactly as it would if the receiver had never processed the request. I let it try again and the receiver appends both rows again.

There are now four stored rows and two pending observations. The second receipt can identify the right batch, carry the right count and pass every sender check I wrote. The sender will finish with an empty pending set. The extra rows remain at the receiver. This is the case I want to see whenever a design claims that a matching acknowledgement handles duplicates.

One alternative is to give up on a batch as soon as the socket accepts it. I save space and avoid that particular retry, but a receiver failure can then cost me observations with no opportunity to recover them. For data I intend to analyze later I would want to understand the consequences of those gaps before choosing that policy.

Another option is for the receiver to remember completed identities and return the earlier outcome for a repeat. Then I care about the interval between storing the rows and remembering the identity. A crash in that interval can reopen the duplication problem. I would want the two effects coordinated and a retention policy long enough to cover the retries the sender can actually make.

## What I would keep from both ends

For a controlled test I would retain a synthetic sequence of distinguishable measurements, the clock reference used for each batch, the serialized capture times and the identity of each attempt. At the receiver I would compare the stored rows with that sequence after deliberately losing a reply. I would repeat the experiment with a clock adjustment between attempts.

I would also run a separate clock test against a reference suitable for the accuracy I need. The arithmetic in the example is exact because I supplied the anchor. It says nothing about the delay in obtaining a time response, the asymmetry of a connection or the drift between updates. A tidy file of increasing timestamps can still be displaced from the events it describes.

The host program exercises the mapping, the receipt checks and the duplicated append with ordinary C values. There is no TCP connection in the test. I use it to decide what to look for when I can observe both ends, especially the case where every local check passes and the receiver still has extra data.

If I come back to those two identical rows, I would like to be able to find their capture history and their delivery history separately. Then I can ask whether two observations were made or one observation took two trips. That answer is worth preserving before I start cleaning up the data.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/15-batch-time
