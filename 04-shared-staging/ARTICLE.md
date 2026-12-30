# One staging area for USB and wireless updates on STM32N6

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![USB and wireless receivers share one staging area before the SSBL checks and applies a candidate](cover.png)

*I wanted to know what a pending update leaves behind when copying stops. A destination that reads “nld” turned out to be a useful answer.*

## An awkward word in a test result

Take the word “old” and replace it with “new”. Give the writer permission to change the first character and then make it fail. The destination now reads “nld”. The new word is still available to the writer. The old word has already lost a letter. If I ask whether there is an update pending, the answer can quite reasonably be yes.

I picked those words for a small C exercise because I wanted the damaged destination to be easy to recognize. With a single success flag, the case would look much like a candidate the installer had refused before touching anything. Looking at both destinations and the pending flag makes it harder to confuse the two outcomes.

That distinction came up when I followed a shared download area through an STM32N6 boot path. An application can receive an update over a wireless link. A second stage bootloader, or SSBL, can receive one over USB. Both paths have a reason to leave a record of work for the loader. What should that record allow the loader to assume?

## Different conversations with the same ending

On the USB side the SSBL is already running. It handles the storage requests associated with the transfer. At the end of the session a callback records the download status, the kind of payload and a length, then requests a reset. The loader will get another chance to look at the result when it starts again.

On the wireless side the application is the receiver. It has its own conversation with a server and its own way of deciding when enough data has arrived. It checks a running checksum against the expected value before recording pending work and requesting a reset. I would investigate a failure of that check in the application, while the server offer and receive history are still relevant.

By the time the installer runs, much of that conversation is over. I would be reluctant to make the installer reconstruct a USB session or decide whether a wireless connection finished cleanly. Each receiver has access to information the other lacks. I want each to take responsibility for deciding whether its own reception is complete.

The useful common questions are about the candidate left in storage. What does it appear to contain? How much should be copied? Which destination can accept it? Can I tell whether the receiver finished deliberately or simply stopped putting bytes in the area? Those questions survive the reset even if the last message from the sender is long gone.

## Why I would share the space

Direct writes have a real attraction when storage is tight. A receiver can put incoming data in its eventual home and avoid a later copy. I would give that option serious consideration for disposable material that can be regenerated. I find it much less attractive for an application I might still need if the next part of a download never arrives.

A separate inbox for each receiver would solve a different problem. A technician could arrive with a cable while a wireless candidate was still waiting for attention. I could preserve both files. I would then need to decide which file gets installed first, whether the other remains eligible and how someone can tell which request won.

For the exercise I assumed an exclusive writer and enough room for a single candidate. Under those conditions I get little out of preserving two independent queues. A shared area gives me somewhere to finish the reception while leaving the eventual destination alone. It also gives me one place to inspect a questionable candidate before I decide what to replace.

That assumption needs teeth in a real system. Imagine a perfectly good pending record from a wireless transfer. Now let a USB receiver start filling the same space before the loader has dealt with the record. Even if the receivers never write at the same instant, the older description can end up referring to newer bytes. Exclusive access has to cover the lifetime of the pending work.

In the startup path I reviewed the SSBL tries pending work before the normal button selection for USB. I can see the advantage of that ordering. I would still want a rule for what happens when the attempt fails and a new download becomes possible. The ordering alone does not tell me whether replacing the evidence of the previous failure is acceptable.

## Where the destination comes from

My first design let the type saved by the receiver choose the destination. I changed that early on. The staged content already says what it is, so a separate field gave me the same fact to maintain twice and a setting to forget. The apply routine takes a size and inspects the beginning of the content instead. An early version treated anything that didn't look like an application as data. The one I reviewed recognizes each format and selects a destination accordingly. An unfamiliar header can stop the attempt before the destination erase.

Now consider a more awkward input. The receiver says it intended to deliver an application. The content looks like a recognized data package. Routing entirely by the stored intent and routing entirely by the recognized header can each produce a clear answer. They can also produce different answers for exactly the same candidate.

For my host exercise I chose to refuse that conflict. The receiver supplies an intended role and the staged content supplies a symbolic header. Both have to agree. This is an extra requirement I put in the exercise. I would need evidence of an actual comparison before attributing the same protection to the loader I read.

My rule still has a blind spot. Suppose a loader image is packaged with the same marker as an application. The intent says application, the header says application and the two agree. The exercise program would install it in the wrong place. One way to catch that is to have the image state its role, or to check the address range it was built for.

There is a cost to the stricter rule. A receiver that cannot identify the format reliably might leave the intent empty or supply an outdated label. An installer that could otherwise identify the content would now refuse it. I would only add this comparison to an actual interface after deciding who can maintain the second description and what to do when it is wrong.

## How long is the candidate?

A storage layout can make this question look easier than it is. The distance to the next area tells me something about allocation. A receiver may have its own limit on the range it can write. The installer checks the size against the selected destination. Later, a loader can read a fixed amount into RAM to run an application. Each of those quantities answers a different question.

In the application path I found an especially good reason to keep them separate. The installer can enlarge the erase span to cover the amount used for a later application load. The copy loop still works from the candidate length. If I recorded only the amount erased, I could easily give someone the wrong impression about the file that arrived.

My example uses the same tiny capacity for the candidate and each destination. I compare a declared length with a separate count of received bytes and require the result to fit. I also refuse an empty candidate. The independent count is another teaching assumption. The actual installer cannot recover a detailed receive history just by looking at a saved length.

I tried two ways to get the length wrong. In one, a receiver claims completion with fewer bytes than promised. In the other, both counts agree on an amount larger than the exercise can store. An equality test catches the first one and accepts the second. A capacity test alone has the opposite blind spot. I want to see both refusals before I spend any of the write budget.

## The first write changes the diagnosis

The first pair of successful trials differ only in where the record came from. Both replace the application word and leave the data word alone. I also included a recognized data candidate with matching intent. That one changes the other destination. Without that case I could write an installer that always chooses the application and still get a reassuring result from the first pair.

Next I restrict the writer to the first character. This is where “nld” appears. The check compares the entire string in both destinations, so an implementation that quietly restores “old” would fail this particular test too. I am testing a deliberately fallible writer with no restoration mechanism. I want the resulting damage to remain visible.

Actual storage can make the damage look quite different. The implementation I traced erases before copying in pieces. A failure early in the copy could therefore affect much more than the part already written. The word exercise leaves the old suffix intact simply because it writes into an ordinary character array. I would never use its suffix to predict what survives an erase.

The pending information stays set on a failed apply in the reviewed path. I can use that to explain why a subsequent startup might try again. To predict a successful recovery I would need to know whether the source and its description survived, whether the next attempt can reach the installer and whether the original cause has gone away. A permanently unrecognized header is a particularly simple objection to assuming another attempt will help.

## What I want on the failure report

I would record the source of the request, the intended and detected roles when available, the length checks and the last operation attempted on the destination. Then I would ask whether pending work is still present. A refusal before erase and a failed write after erase deserve different instructions even if both leave that final answer unchanged.

If the requirement were to keep the previous application available throughout replacement, I would reopen the layout decision. I would want a design that preserves a usable previous image and specifies how to choose between images after an interruption. The shared download area by itself gives me a place to receive a candidate. My little broken word is the reason I stop the claim there.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/04-shared-staging
