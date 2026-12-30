# Which application came back after a HaLow firmware update?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![HaLow OTA update with length and CRC32 checks, an SSBL copy after reset and a version report in a new session](cover.png)

*I followed an STM32N6 application from a version inquiry to a reset and found a question only the next session could answer.*

## The release I want to hear from

If I were sitting at the server during an application update, the message I would most like to receive would come from a connection that did not exist when I started sending the file. I would like the device to come back after restarting and tell me which application it is running.

That sounds like a modest request. To interpret the answer I need to remember which release the device was offered, whether it asked for that release and what happened between receiving the last bytes and starting the next session. The component that made the request is the very application I hope to replace. Its account of the update has a natural stopping point.

I found an earlier summary reporting a successful over the air update. I also found a test guide with estimates and a development record in which verification was still pending at the time of writing. I could not tie a particular offer in the revision I reviewed to a continuous set of observations through reception, reset and a report from the running application.

I decided to work backwards from the report I wanted. What would the application have to tell me? What evidence should I collect from the second stage bootloader, or SSBL, before that? And what could I reasonably expect the server to know when it finished sending?

## The device gets to ask twice

The application uses a Wi-Fi HaLow connection to check what is available. The server can describe the releases it has. The device compares the offered application version with its own and looks for a strictly newer release. When different kinds of updates are available, the application check gets priority in the decision path I followed.

There is a useful outcome here that can disappear in an update dashboard. A successful inquiry can end with no transfer at all. If the device already runs the offered version, I want to distinguish that quiet ending from a failure to ask for a file it needed. The absence of a download by itself tells me very little.

I would check the connection settings before drawing conclusions even from a missing inquiry. The default service settings I saw on the device and the server differ. An operator may already have aligned them. I would verify the effective settings for the run before diagnosing version selection from a server that heard nothing.

The second request is the interesting one. It tells the server to begin delivering the payload. Between learning about a release and asking for its bytes, the application has work to do locally. That gap is one reason I like the device having control over when the transfer starts.

## Why the gap matters to the receiver

The preparation routine asks the inference workload to pause. If that preparation fails, the routine can return before the transfer begins. It also prepares the download area by erasing ahead of reception. The task checks for trouble with the connection before it asks the server to start streaming.

That pause had a problem of its own. The update task has a higher priority than inference, and it kept the processor busy while it waited for inference to finish. Inference couldn't finish without that processor. My earlier notes listed a longer timeout as one possible fix. It would only have extended the same standoff, so I made the task sleep between checks. I have no log comparing the wait before and after. Around that time inference also stopped for a different reason, and no change to this wait would have helped with that.

Suppose the server began sending as soon as it returned the description of a new release. The receiver could be busy preparing storage just as the incoming data began to accumulate. I would have to account for where those bytes could wait and how much could arrive before the application was ready to process them. A separate request lets the receiver postpone that particular problem.

There is still a period when the connection can disappear. An offer may have arrived, local preparation may have succeeded and the request itself may fail. I would like a test report to preserve all three observations. Otherwise the person looking at an empty download area may start investigating the receive loop even though the server never got a request to send the file.

I also noticed that estimates for preparation and transfer appear in the supporting material. They are useful for thinking about when a wait might be too short. I would measure the intervals separately on the intended setup before giving anyone a completion time. Starting the clock at the first payload byte would quietly leave all that preparation out of the result.

## A moving offer

The server complicated my plan to remember the expected release, and I had added the complication myself. It used to read its catalog once per connection. I moved the read into each request so that a replaced build would show up without a restart. Testing got easier. The request handler now resolves the file for the selected target from a catalog read that happens after the offer.

Consider a publishing change between those reads. The device has already taken a length and an expected checksum from the earlier description. It may even have prepared storage on that basis. If the selected file changes, the sender and receiver could each be following a perfectly sensible description of a different file.

I have no observation of that happening during a transfer. I use it as a design question because it affects what I would put in the test setup. I could keep the offered artifact fixed for the duration of the exercise. Alternatively I could require the request to identify an immutable release and have the server decline if it can no longer supply it.

The little host program takes the first approach. I give it a stable offer and track the expected release outside the restarting application. That assumption is easy to arrange for a fixture. In a deployment where publication and download can overlap I would revisit it before interpreting a checksum disagreement as evidence against the link.

## What the checksum covers

The preparation tool calculates a length and CRC32 for the file. The application accumulates a CRC over incoming bytes as it buffers them for storage. It flushes remaining data before moving into verification. A mismatch leads to an abort. A match allows the path to record pending work and request a reset.

I would describe the match in terms of the input stream and the expected value supplied for it. A calculation performed on incoming data gives me no independent reading of the destination after the loader copies it. If the question concerns that later copy, I would need evidence from the copy or a separate comparison of the resulting contents.

There is a similar limit on the identity of the publisher. A file and a matching CRC can be supplied together. Agreement between those two values cannot tell me who authorized the release. The presence of an image header would leave me with the same question. I would ask for separate evidence of authentication before making any claim about a trusted publisher.

Length deserves its own trial. The receive routine I read moves towards verification when the accumulated count reaches or exceeds the expected size. To decide whether extra data can get that far in a particular build, I would also have to examine how the caller divides and limits its input. The comparison alone is insufficient evidence of an observed overrun.

For the exercise I chose a stricter condition. I reject both a short stream and a stream containing an extra byte before I consult the checksum result. Then I supply exactly the promised amount and a failed checksum. Those cases let me ask whether the observer can explain why a transfer stopped without relying on a general verification error.

## The next boot has a different job

After verification the running application can record the work it wants the SSBL to do. It can request a reset. I can still imagine a test ending between those events and the next observation of loader startup. In that record I would leave the reset unconfirmed. A request made from the old application tells me what it intended to happen next.

When the SSBL starts, it has to recognize the staged contents, prepare the selected destination and copy the candidate. A failure here occurs after the application has already had a good reason to accept the incoming stream. Asking the server to print its final byte count again would leave the most important part of that failure unexplained.

An earlier design describes version verification after copying. I could trace the installation work in the current path without finding the corresponding check of the running application version there. I would rather ask the application that actually came up. I would also record how it obtained its version. A value read from the offer and saved before reset could repeat my own expectation back to me.

For a practical test I would choose a release label supplied by the running build and collect it in a fresh exchange. I would relate that exchange to the device and the attempt I was following. If different builds can carry the same label, I would need a more precise way to distinguish them. Even a well chosen label answers a narrower question than a sustained health check.

## Three endings for the same download

The last trials in my C example start from the same successful copy. In the first, the application is silent. The observer cannot decide which release is running. The application might never have reached its reporting code, or the connection required for the report might have failed. I want to keep both possibilities available.

In the next trial the application answers with the previous version. That is useful new evidence. I can investigate which image was selected and where the reported version came from. I would resist calling this a successful rollback without an observation of a mechanism that actually selected a previous image.

Finally the application reports the release that was offered. Given the assumptions of the exercise, I can close the version check. All three endings share the same server activity, received length and checksum outcome. The difference only appears when I let a new session speak for itself.

That is the part I would add to a test plan first. Save the offer before the download begins, keep the loader result beside it and leave a space for the application that comes back. The example below shows what I would write in that space when the most interesting message of the update never arrives.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/06-halow-ota
