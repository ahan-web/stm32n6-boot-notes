# A valid RS-485 reply arrived during the wrong poll

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Rejecting a late RS-485 reply from B while polling A and recording each instrument’s own readings](cover.png)

*I wanted discovery to leave each sensor with a history I could trust, even when responses came back in an inconvenient order.*

## The sample that belongs to nobody yet

Imagine a controller looking for two instruments on a shared bus. It asks the first one a question and hears nothing. It asks the second one and gets a perfectly ordinary reading. Then, while trying the first instrument again, it receives another perfectly ordinary reading from the second one. Where should that last value go?

I find this a better starting point for discovery than a diagram of a successful request. The reply may have survived the trip intact. Its sender may already be in my list of known devices. I could put the value in a plausible place and end up with a history that is wrong in a way that would be very hard to spot later.

The STM32N6 sensor path I looked at involved a boot scan followed by repeated requests to individual slaves. There were several things to learn before regular polling could begin, including which candidates answered and which request format produced a usable response. The eventual consumers needed a sequence of measurements for each source. That last requirement shaped how I thought about the very first probe.

If I let the order of discovery define the identity of a sensor, the second instrument in my example can become the first entry in a list. That is fine for iteration. It becomes dangerous if another part of the program interprets the first entry as a particular instrument. I want to be able to reverse the order of the successful probes without changing the owner of a single reading.

## What a probe is trying to establish

I start with a bounded set of candidates and a description of what I intend to request. A candidate tells me where I plan to send a question. A successful exchange establishes that something answered under a particular set of conditions. Whether I should continue to call that source available after several later failures is a separate decision.

For a Modbus style exchange over RS-485, the conditions include more than the slave identifier. Serial framing has to be understood on both sides. The response has to make sense for the requested operation. I need to know how many bytes of data I expect and how to interpret them. A valid integrity check is one part of that acceptance decision.

I would keep the current request description available until the parser has reached a verdict. It is easy for a polling loop to advance its index as soon as the transmit operation finishes. If the receive path consults that moving index to decide who owns a reply, the program has made a scheduling detail part of the measurement.

In the small example I wrote, the caller passes the intended slot directly to the validation function. The function can inspect the reply, compare it with that slot and decline to change anything. I deliberately limited the program to one outstanding request. This keeps the question of ownership visible without requiring a scheduler or a complete serial implementation.

## A scan has a budget

One design I considered was to try every plausible combination until the controller found something that worked. It has an appealing quality during bring-up. An instrument with a surprising configuration might still appear without anyone having to remember how it was set up. The awkward part is the time spent waiting for instruments that are absent.

A silent candidate can consume a full response window for every operation and framing combination I try. Add retries and another pass through the list and the cost multiplies. If I want to estimate startup behavior, I need to follow the timeout actually passed to the receive operation. A constant with a promising name somewhere near the scan code is a poor basis for that estimate.

My first boot scan did less work than a normal poll. It read only the header of a reply, and it could miss a device that regular polling was able to read. I brought the two paths closer together. The probe now waits before the first request, retries and reads the complete response before it registers a device. I made those changes together, so I can't say which one mattered most. The price is easy to see. Every address with nobody behind it now takes longer to rule out.

For a known installation I lean toward a narrow candidate list and a bounded set of supported request shapes. I can give a silent instrument another opportunity in a later pass while allowing the rest of the system to start. That choice needs an explicit answer for devices that become ready after the scan. A list frozen at startup can miss a late arrival for an entire session.

A background discovery pass would reduce that particular risk at the cost of taking bus time away from regular polls. If a downstream algorithm depends on regular spacing, I would want to account for those interruptions before enabling it. This is where a question that looked like simple device enumeration starts to affect the meaning of the measurements.

## Two slots and a late reply

For the companion C program I chose two fictional identifiers and gave each a counter and a last value. Both counters begin at zero. A first accepted response establishes discovery for that slot. I made the first accepted value for one instrument zero as well, because zero is a particularly good way to expose a program that confuses a reading with presence.

The first poll gets no reply. The second discovers the other instrument. At this point one slot has a value and the other has no history. I then feed the validator an intact reply from the known instrument during a request to the silent one. The sender is recognizable, the operation matches and the payload has the expected size.

I chose to discard that reply. Assigning it to the pending slot would obviously mix sources. Assigning it to the known sender is more tempting. I would then be accepting a sample outside the request that was supposed to establish its place in the sequence. In this exercise I have no evidence about which earlier exchange produced it or how old it is.

That choice costs me a potentially useful measurement. A different protocol might carry a source timestamp and a sequence number that let me accept late data into a separate history. I would still want a policy for whether an out of order sample can update the current value. In the exercise I have deliberately given myself too little information to make that decision well.

The test compares both slots after every step. This catches a surprisingly subtle implementation error. A function can return a rejection to its caller after it has already updated a counter or copied the payload. If I check only the return value, I will celebrate a successful rejection while the next consumer sees the rejected sample.

## When the sender matches too well

There is a harder case that my example cannot solve. Suppose I issue the same request to the same instrument twice and the first response arrives during the second window. Every field the validator examines can agree. The late response and a fresh response may be indistinguishable at this level.

That limitation matters when choosing a retry policy. I would investigate how the receive path establishes a clean boundary after a timeout, what the instrument can do with a delayed request and which timing assumptions I can actually verify. If freshness is essential, I would look for a measurement counter or another independent indication from the source. More checks on the same unchanged fields cannot recover the missing information.

Two physical instruments configured with the same identifier pose a related problem. A neat table indexed by slave number gives me a place to store a reading. It does very little to establish that a single physical instrument owns that number. I would keep installation checks and evidence of conflicting responses separate from the ordinary discovery result.

There is also a semantic check after ownership, and it caught me twice. The protocol document gave one scale for a register. A meter told me the device in front of me was using another, so I changed the conversion. Later the device firmware was updated and the scale changed again. Neither change would have shown up as a bad frame. I had to find every place that had learned the old scale, including a script that prepared training data. I would bind the decoding rule to the device profile it was checked against.

## What I carry into the next poll

I would keep the last accepted value, the time of that acceptance and the outcome of the most recent attempt as distinct pieces of state. That gives a caller the option to display a previous reading with its age while another consumer declines to use it. A timeout should have a visible effect on freshness without rewriting history.

The little program stops at the count and value. I can run it without a transceiver and learn whether a wrong sender, a failed integrity check, a different operation or a short response changes either slot. I cannot use it to predict how long a scan will take or how often a real instrument will answer.

The question I began with still makes a useful review exercise. I would hand someone the late reply and ask them to point to the request that makes it eligible for a particular history. If that request cannot be identified, I would like to see two unchanged slots and a reason for passing up the sample. The next stage of the system will have a much easier time explaining the gap than explaining a reading borrowed from its neighbor.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/11-bus-discovery
