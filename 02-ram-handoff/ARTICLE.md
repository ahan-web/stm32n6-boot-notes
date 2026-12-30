# Who can confirm a RAM handoff on STM32N6?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![FSBL loads the SSBL, the SSBL checks the application and the application reports entry](cover.png)

*The last message from a bootloader comes surprisingly early. I followed the work still ahead of it and looked for an observation the application could make.*

## The line I would have put at the end

If I had to pick a line from a boot log to mark the start of the application, I would have been tempted to pick the one that announces the jump. It comes after the loader prints the initial stack and entry values. It even gives me a convenient place to stop reading when I am comparing a good run with a bad one.

In the bootloader code I wrote for my own dev kit, I went looking for the statement immediately after that message. It calls another routine. Inside that routine the loader still has to stop its USB device, deal with interrupt state, change the vector table, select a stack and finally call the application entry point. All of that work lies on the far side of the line I was about to use as evidence.

There is a practical reason to put a message there. The loader is about to give up a channel it uses to talk to me. If I move the print closer to the transfer of control, I may lose the means to see it. I would keep the early message and change the question I ask of it. Did the loader accept the candidate and reach its departure routine?

That leaves a second question for someone else. Did any application code run? To decide where to look for that answer, I had to go back through the earlier copies and work out what each one buys me.

## Two trips into RAM

I started at the first stage bootloader, or FSBL. Its startup path calls a boot helper. The configuration for that helper selects a load into internal RAM for the second stage bootloader, or SSBL. The layout makes room for an image header before the vectors. I need both the call and the configuration to understand what the first loader is trying to start.

The name of a helper can be misleading here. From the perspective of the first loader, its next executable is the thing it wants to boot. From my perspective as someone waiting for the application to come up, that executable is another loader. A successful first transfer can leave me watching code that has yet to read the application.

Inside the SSBL I found a separate read for the application. The helper checks that it can use the storage interface and requests a fixed span into RAM. A failure takes a diagnostic path before the code that inspects the application vectors. I would investigate that failure with the storage and destination assumptions in front of me. Changing an entry value would be an odd first experiment when the read itself failed.

The fixed span also changes what I would put in a test report. A request to copy a configured amount tells me how much the loader asks for. It says very little about how much of that space belongs to the particular build I intended to ship. Several builds could fit within the same request. A successful read would look much the same for all of them.

Suppose an older image still occupies the source location. The copy can succeed, the entry can look plausible, and I could eventually see a perfectly healthy application. If my question concerns a particular release, I will need a way to identify that release as well. For the narrower handoff question I decided to settle for evidence of entry and state the limit explicitly.

## What the loader is willing to call

After the application read, the SSBL looks at two values in the loaded image. It checks whether the initial stack value falls within an allowed range and whether the entry value has its low bit set. The rejection path is separate from the read failure. That distinction makes it possible to ask whether the data reached RAM in a form the loader is willing to use.

I like to draw a small counterexample beside those checks. Imagine a header placed where the loader expects the vectors. The copy can still finish. The first values might give the loader an obvious reason to reject the image. They could also happen to satisfy those narrow tests. A range comparison and a single bit test leave a great deal of the image unexamined.

Even with the right layout, an entry carrying the expected bit can point somewhere unintended. I found no check in that pair of conditions that establishes membership in the intended executable body. I would want a separate review of the permitted destination and the actual image extent before relying on such a property. I would also need separate evidence for any claim about who produced the image.

For the public example I represented the outcomes of the two comparisons with separate flags. That lets me remove the stack condition while leaving the entry condition intact, then do the reverse. Both trials should reach the same rejection. Neither should depend on a real address, a particular memory arrangement or a compiler willing to call a value I just invented.

## The interval when the old owner is leaving

The shutdown sequence gave me a different set of counterexamples. Consider a good image and an old periodic tick that is still active. Fixing the image layout would leave the tick exactly as it was. Or take a quiet system where the vector table still selects the loader. In that case I could repeat the shutdown and still have a context problem.

My handoff routine asks USB to stop and deinitialize. It disables interrupts, suspends the tick, clears timer state and walks through interrupt controls to disable sources and clear pending requests. It then selects the application vector table and changes the stack and control state. Interrupts are enabled again before the call through the entry pointer. I care about the ordering because each change narrows what the old code can safely assume.

An earlier description of this handoff illustrated the final transfer with assembly. My implementation expresses the last call in C. For a discussion about responsibilities I can work with either description. For a review of what happens to the stack between changing it and reaching the application I would want the instructions generated for the exact build. An old illustration cannot answer that question for a new executable.

I also have to be careful with verbs. I can see the requests to stop the USB device. The routine discards the return values of those calls. Writing down that the device was quiet would require another observation. In my example I deliberately ask for a stronger fact than the presence of a shutdown call. The test supplies the answer directly so the distinction stays visible.

## A boot record that can contradict itself

I wrote a small program that takes an account of a single boot attempt and returns the earliest reason I have to withhold an entry verdict. It runs on a host. It never tries to transfer control. The first fields describe whether the SSBL and application were loaded. The next pair describe the vector tests. Then come the state of the departing sources and the selection of the incoming context.

I gave the final field to the application. In the complete record every condition is true, including that last one. The program reports an observed application. I can make a much more interesting record by taking the complete one and changing just the first copy result. Now the application claims to have run even though the FSBL failed to load the only path by which it could have reached it.

I want that contradiction. It tests whether the evaluator trusts the last positive signal more than the prerequisites. In this exercise the earlier failure wins. In a real investigation I would also check whether I had accidentally combined a fresh loader failure with an application message buffered from a previous run. The host program assumes the observations belong together. It has no way to check their origin.

The two cases I would put beside each other are the active tick and the old vector table. They have identical copy and vector results. They even share the optimistic application flag. The evaluator stops at a different condition for each. That gives me a reason to keep the cleanup and selection fields separate even if I usually expect them to change in the same short routine.

The last trial takes away just the application witness. Everything the loader needed to do could have gone well. The result is unknown. Calling that trial a failed boot would add information I do not have, just as calling it a success would.

## When a heartbeat disappears from the test

Before I had any heartbeat to look at, the loader printed plausible vectors and the new application stayed silent. My first suspect was the copy. I put an older application through the same install, load and jump, and it ran. That moved my attention from the loader to the new image. A change to its link layout produced the first sign of life. I also had to sort out interrupt handlers that competed for the same names. Near the end I almost called a working run a failure because the serial port had come back under a different number.

The debugging record from the end of that work gave me a useful example of positive evidence. It described the application USB serial interface appearing again and included a heartbeat from application code. I can give those observations different jobs. Seeing the interface return tells me something about the host connection. Seeing the application produce its own message puts execution inside code I wanted to reach.

Then I checked the switch that controls heartbeat logging in the application source. It was off. If I copied the earlier acceptance procedure verbatim, I could wait for a message the build had no intention of sending. That discovery made the unknown result in the little program considerably more useful to me.

For a new test I would pick an application action enabled in the exact build, decide how to associate it with this attempt and record where in startup it occurs. An early marker would answer the narrow entry question. A later response from a running service would give me evidence about more of startup, at the cost of leaving a larger interval to investigate if it never appeared.

I would keep the loader message too. With both ends of the interval marked, I can describe how far the evidence extends even on a quiet run. The public example below lets you take away either end and see how the diagnosis changes. I suggest starting with the last trial and asking what observation you could actually collect from the application you ship.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/02-ram-handoff
