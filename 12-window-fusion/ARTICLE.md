# What should a sensor report before its first neural result?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Sensor A retains its last valid vote after a failed update while sensor B awaits its first vote](cover.png)

*I followed two interleaved streams to see what a rule can say now and how long a windowed result stays in the conversation.*

## A result with two ages

I would like to put two small numbers beside an inference result. One tells me which sample the application has just received. The other tells me which sample closed the window behind the neural result it is currently using. On a busy display I might hide both of them. While debugging the decision, I would find it hard to give either one up.

Consider a sensor that produces a measurement on every successful poll. A rule can examine the new measurement immediately. A neural model takes a window of observations and runs again after a certain number of additional samples. By the time the rule has something new to say, the most recent neural result may describe a window that ended a few polls ago.

There is also a period when that second number has no value at all. The application has started, measurements are coming in and the first window is still filling. I can initialize a number in memory very easily. Giving that number the meaning of an actual inference would be a much more consequential decision.

An earlier STM32N6 build could finish an inference. After I changed the tools and moved the weights, the first inference stopped coming back and samples piled up behind it. I was also only starting to collect the measurements I wanted for training. So I switched inference off and finished a complete path from sample to decision using rules alone. When inference came back, it had to join an application that already gave an answer for every sample. I kept the rules, and that left me with a question I still find useful, particularly with several sensors sharing a processing thread. At exactly which sample does the neural result begin to count?

## Count in the right stream

I started by drawing one row of samples in the order they reached the thread. I alternated two letters to indicate their sources, then let one source answer twice while the other stayed quiet. If I draw a box around the last few entries in that row, I have a perfectly good picture of the thread's recent work. It would be a strange input for a model intended to describe one instrument.

I need a second drawing with a row for each source. The window advances along its own row. So does the counter that decides when to run again. If I keep separate buffers but share the counter, a busy instrument can still change the evaluation schedule of its neighbor. That bug might survive a test where the instruments always respond in the same order.

The same reasoning applies after inference. Suppose I put the latest classifier output in one convenient place next to the model handle. The next sample to arrive might belong to an entirely different source. I could then present a decision that combines a perfectly valid rule observation with a perfectly valid neural result from across the bus.

My preference is to keep the window, the scheduling counters, the last usable output and its availability together under the identity of the stream. The computation resource can still be shared. If completion is asynchronous, I would carry enough information with the job to return the output to the right stream and the right generation of its history.

That last qualification matters after a restart of just one stream. A result can come back with the right sensor identifier and still refer to a window that the application has already discarded. I would want a way to reject that result before it makes a newly initialized history look ready.

## A small enough window to remember

For a host exercise I reduced the window to three observations and scheduled a new evaluation every second observation after the first full window. I gave the sample rule a single value to recognize. In place of a neural network I used a sum that produces a binary vote. These choices let me do the arithmetic while looking at the stream.

The first instrument starts with four, two and one. The rule marks the first sample. At the second sample the rule is quiet and there is still no vote. At the third the window sums to seven, enough for the invented classifier to mark it. The rule on that particular sample is quiet. I now have a positive contribution whose origin is easy to identify.

The fourth sample is another four. The rule marks it immediately. The window has moved but the next scheduled evaluation is still a sample away. The display can now show both contributors even though they describe different endpoints. This is the first place I would check if a trace appeared to show the network running more often than intended.

The second instrument has been contributing its own observations in between. I arranged for its first evaluation to fail. It has a complete window and a current rule observation, yet it has never produced a usable vote. Counting samples alone would tell me that it was ready. Looking at the result of the evaluation tells me something more useful.

## Missing, negative and carried forward

A negative vote can be a perfectly good result. I need to distinguish it from a missing result even when the visible display looks the same. In the exercise a quiet display can occur while waiting for a first vote or after a successful evaluation has produced a negative vote. The output includes a small availability message so I can see which happened.

I gave the first instrument a different failure. Its fifth observation closes a scheduled window, but this time the evaluation fails after a previous success. I chose to retain the earlier vote in the example. The next observation still uses it. A later successful evaluation finally replaces it with a negative vote, which needs to be just as capable of changing the display as a positive one.

That choice is easy to defend for a short, regular interval between successful evaluations. It gets much harder to defend if the processing path keeps failing. An availability flag that stays true forever tells me only that a success occurred at some point. I would also want to know when that success occurred and how many attempts have failed since.

I can imagine a policy that discards the vote immediately on a failed evaluation. That makes failure visible quickly and avoids using an older result through a gap. It also changes the behavior of the combined output whenever a single evaluation is missed. I would compare the two policies using the same sequence of observations and failures before deciding which behavior a consumer can interpret.

Another option is to publish combined results only at window boundaries. That gives me an attractive alignment between contributors. It also leaves a consumer waiting through the first window and hides rule observations that occur between evaluations unless I provide a separate stream for them. Whether that is acceptable depends on the question the consumer is asking.

## What a sample count leaves out

I chose the length of my window as a number of samples, using an estimate of how quickly the controller could get around the bus. The polling interval I measured was much longer than that estimate. The window still held the same number of samples, and it now covered far more time than I had pictured. The wait for the first result grew with it. So did the gap between evaluations and every other delay I had expressed as a count. Nothing in the code looked wrong. The interval can also move while the system runs, because one device that starts timing out delays the next reading of the others. A regular schedule at the processing thread can hide an irregular schedule at the sensor.

I would keep capture times through the queue and look at the spacing inside the window. A long gap in the middle may deserve a different response from a delay after the final sample. In the first case the window itself may violate the conditions under which the model was prepared. In the second case the window may be internally consistent and simply old by the time I use it.

There is a useful experiment here that needs no new model. Take the same sequence of values and give it two different sets of capture times. If the output is identical, I have learned that this part of the policy is insensitive to time. That may be exactly what the implementation specifies. I would still ask whether the intended use depends on a time limit elsewhere.

The companion program has no clock. Its scheduling decisions are entirely in the sample domain. That keeps the failed evaluations and the two streams easy to follow, and it sets a firm limit on what I can conclude about how long any result remains useful.

## A trace I would keep

For each combined observation I would keep the source, the current sample position, the position of the last successful window and the outcome of the latest attempt. I would add the current rule contribution and the identity of the vote that was used. With that information I could explain why the display changed on a sample that never triggered a neural job.

I would test the trace by removing every observation from the second instrument and checking that the first instrument follows the same sequence of decisions at its own sample positions. Then I would put the second instrument back and fail its first inference again. That gives me a direct check for an accidental shared counter or a result that leaked between streams.

These are tests of bookkeeping and policy behavior. I have no basis here for a claim about detection rates, false alarms or a protective effect. Even a flawless trace through the host example would leave those questions open. They require an evaluation designed around actual outcomes and the conditions under which the system is used.

What I value about those two numbers beside the result is how quickly they make a disagreement concrete. I can point to the measurement that changed the rule and the older window that supplied the vote. When the second number is still missing, I can say exactly what the application has been able to observe so far.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/12-window-fusion
