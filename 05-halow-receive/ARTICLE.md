# Debugging Wi-Fi HaLow from DHCP to the UART ring

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Wi-Fi HaLow reception checks from DHCP and TCP through the UART ring buffer to the binary parser](cover.png)

*A server had already received application messages. I still wanted a way to account for a newline travelling in the other direction.*

## Which direction did the evidence travel?

One line in the development history of the firmware I wrote for my own dev kit caught my attention. A server on a computer had received application messages from a device using a sub-GHz HaLow modem. The entry sat beside successful checks for joining the network, obtaining a lease and opening a TCP connection. It looked like a good place to close a connectivity investigation.

Further on, the same history described trouble keeping count of bytes arriving at the microcontroller. I went back to the server observation and drew an arrow beside it. The messages had gone from the application towards the computer. The bytes I wanted to account for were coming from the modem into the application.

Of course the device had already received information to get that far. It had to learn something about the state of its connection. What I lacked was a controlled comparison between a known incoming payload and the bytes the application consumed. Short responses that happen to parse successfully leave plenty of room for a problem with a longer stretch of binary data.

I decided to read the record as two investigations. One concerns how far the device got through joining a network. The other starts at a local serial interface where someone has to take responsibility for every byte. They can produce very similar reports from the point of view of a task waiting for the next message.

## A lease is a useful place to stop

My earlier network investigation contains a particularly helpful before and after observation. There was a problem with the bridge at the access point. After a correction the record shows the DHCP exchange completing and the device moving on to its TCP connection. That gave me a concrete reason to keep address assignment separate from joining the wireless network.

Imagine a device reporting that it has joined, then waiting for a lease that never appears. I would like to know whether the request reached the part of the network that could answer it. Did a reply come back? Could the modem report that result to the controller? Changing the application message parser at this point would leave several much earlier questions unanswered.

The historical bridge correction is useful evidence for that incident. It would be a poor diagnosis to print automatically whenever a new test lacks a lease. A controller that misses the response from its modem might give me the same apparent symptom. I want to record the last observation I have before assigning blame to a component.

The source helped me place the next check. The connection task handles the access point and lease before moving to a separate step that opens TCP. I can therefore describe a run in which a lease is present and a socket is still missing. If I fold both observations into a single connected flag, I lose a useful starting point for the next investigation.

One run showed me why the TCP step needs its own evidence. The server had already accepted the connection while the device was still waiting for an event that the modem only sends for incoming connections. Each retry left another socket open until a new one couldn't be created.

## Following the byte through the selected build

The path I kept came after several that didn't last. Polling often caught only the start of a reply. My first attempt at direct memory access, or DMA, never raised its interrupt, so I fell back to interrupt reception. That worked all the way to messages at the server. I returned to DMA anyway, because firmware downloads were coming to the same link and I hoped to take some load off the processor. This time the system hung. A handler was waiting for a timeout, and the tick that measured it couldn't advance until the handler returned. Once I removed that path, replies arrived with their endings missing.

Letting an interrupt collect what DMA left behind got me back through DHCP, TCP and outgoing messages. I could have stopped there. Then I tried to download a complete firmware file, and it stalled at a different place on different runs. Two paths were taking bytes from one receiver, and a parser looking for lines could consume part of the binary payload.

I went back to interrupts, and the first version failed too. A task was still reading the hardware directly, and printing every byte slowed it enough for the receiver to overrun. The version I kept has one rule. During normal reception, only the interrupt reads the receiver and the task reads only the ring. It can cost an interrupt for every byte. I took that over a faster path whose bytes I couldn't account for.

The driver still contains code from those earlier arrangements, so I checked which one this build selects before reading further. It disables DMA reception. In the corresponding initialization path the driver enables UART interrupt reception. I then followed the interrupt handler, which drains available input and passes each byte to a routine that puts it in a software ring. In that branch I could see the write position advance alongside the store.

The task has a different job. It takes captured bytes out of the ring and interprets them. During reception of an update it can read a line announcing a length, then switch to consuming that many raw bytes. I can follow those responsibilities without knowing the text of any actual modem command.

This description is deliberately limited to normal reception. Initialization and an explicit flush can involve other operations on buffered data. If a trace crosses a flush, I would label that event before comparing counts. Otherwise a deliberate discard might become a very convincing report of a missing byte.

A configuration switch, an initialization branch and a handler that actually moves data give me a coherent reading of the source. For a device on a bench I would also want to establish which build was loaded. The history spans different choices, and a perfectly accurate diagram for an earlier build can send me to the wrong producer.

## A cursor can get ahead of the data

My migration notes also record how the overlap looked from the inside. The reported write position advanced too far relative to the incoming data. I would be careful about translating that observation into a claim that the radio delivered a duplicate packet. A local counter can get ahead even when the sender emitted exactly what it intended.

Think of a producer that places a byte in a ring and advances its write position. Now let another path advance the same logical position for the same event. The consumer has been promised more data than the first producer supplied. Depending on the implementation it might encounter stale storage, an unexpected value or a gap. Those possibilities call for different evidence from a repeated transmission over the air.

There is an important distinction here between having multiple ways to notice an event and having multiple ways to claim its bytes. An interrupt can wake a task while a DMA engine remains the only component doing the capture. That design can work if everyone agrees how to calculate the newly available extent and what happens when notifications overlap.

I would want to see that calculation exercised at a wrap, after a repeated notification and after a delay long enough for several arrivals. For the software ring in the selected path, the question is narrower. How many times did the producer advance for the arrivals I supplied? I can write a small experiment for that question without trying to reproduce a particular peripheral race.

## Why I put a newline in the middle

I chose a payload consisting of a letter, a newline and another letter. The first letter goes in the last position of the ring. The newline lands at the beginning. The final letter follows it. This puts two tempting mistakes next to each other. A consumer might stop at the end of the array, or it might decide the newline marks the end of a message.

The actual task gave me a reason to include that second trap. During the raw portion of a receive operation it keeps track of how many bytes are still owed. A line break in that portion has the same standing as any other byte. A parser that continues to search for lines could turn perfectly good input into a short payload.

In the host exercise I already know the expected extent. I skip the announcement and compare the bytes in order. Only the array index wraps. The logical write position keeps advancing, which makes it easy to subtract the starting position and compare the result with a separate arrival count. I use short samples so capacity never becomes the reason for a failure.

For the faulty producer I add another advance after each arrival without adding a second byte. The exercise stops at the disagreement between position and arrivals. It would be tempting to print whatever the consumer found in the holes and diagnose a parsing problem. I would fix the promise made by the producer before trying to interpret those positions.

Then I remove the extra advance and stop the sample after the newline. Now the producer has kept an accurate count of a short input. In a live system I would need a reason to declare the input finished, perhaps a session ending or an agreed wait expiring. Here the end of the supplied sample makes that decision for me.

My favorite trial keeps the count correct and changes the final letter. It passes the position check and supplies enough data. Only a comparison with the known contents catches it. That is why I want a reference payload whenever I use counters to investigate a receive problem.

## What I would collect on a live run

The exercise has a luxury I rarely get for free in a device. It knows how many bytes arrived independently of the cursor under test. If I derive both quantities from the same write position, they will agree through some very interesting failures. I would look for a controlled sender and, where available, a separate observation of the serial stream going into the controller.

I would line up the connection milestones, the announced payload length, the producer advances and the amount consumed by the task. I would mark any flush or restart in the same record. For an input with a known pattern I could then ask where its first unexpected byte appeared and whether the count had already gone wrong there.

I would keep an eye on the cost of the selected design too. Giving the interrupt responsibility for capture leaves work to do on every arrival. A busy task can fall behind a perfectly accurate producer. The little ring exercise deliberately avoids that case. Establishing a useful operating limit would require observations under the intended load, including what happens when the ring fills.

The server message that started this investigation still belongs in my report. I would put the direction beside it and leave space for a separate incoming comparison. A lease, a socket, a message at the server and a correct binary sample in the application each give me a different reason to move on. The last of those is the one I can practice with the host program below.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/05-halow-receive
