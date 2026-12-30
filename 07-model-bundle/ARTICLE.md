# Which weights did the next boot actually use?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![An OTA bundle pairs weights with preprocessing parameters, verifies the copy and compares the running pair with the saved version](cover.png)

*I wanted an OTA update for STM32N6 inference to answer a question about the input vector as well as the model.*

## The smallest change I could ship

Suppose I take a signal that normally sits a little above zero and change the way I center it before inference. I leave the sample order alone. I keep the same number of features and the same signed integer representation. I can feed the resulting buffer straight into the old application. Every length check I would usually make at that boundary can pass.

Now imagine that I learned the new center while preparing another set of weights. If I send just those weights to a device, it will gladly continue subtracting the old center. Somewhere between the sensor and the first multiply I have introduced a difference that looks perfectly ordinary in a memory dump. The network can even give me a plausible answer.

That possibility changed what I expected a model download to carry. I started with a practical attraction of updating weights over the air. When the generated computation stays compatible, I can leave a great deal of application code alone. I still like that property. The difficult part is deciding which other bytes have to travel with the weights for the computation to mean what I think it means.

For the STM32N6 path I looked at, the interesting companions were the parameters used to normalize features and represent them at the integer input. Those values have a life on both sides of deployment. Someone preparing the model uses them to construct inputs. The application needs to reconstruct the same transformation from measurements long after the training environment has gone away.

## What counts as a pair

I find it helpful to draw a line through the first input vector and ask which decisions are already behind me at that point. The measurements have units. A feature occupies a particular position. A window may be laid out with time advancing along one dimension or another. A real value has been rounded and might have reached a limit of the integer range. The weights downstream were selected under assumptions about all of that.

Some of those decisions can live in a small parameter block. Others are baked into the application. If I exchange two feature columns in the producer and keep the parameters in their old order, the file can be internally consistent while the producer is wrong. Packaging the parameters with the weights solves one particular coordination problem. It leaves me with a reason to name the input contract that the application implements.

I used a deliberately small convention in the companion exercise. Each half of a candidate carries a group number. The reader recognizes one format and one graph. A candidate with two different groups is refused even if both pieces arrived intact. The numbers are invented, and their small size makes it easy to change one field at a time while reading the program.

In a release process I would want to know who assigned those groups. If I can take yesterday's parameters, put today's number on them and get a green build, I have only moved the original mistake upstream. I would generate the pair from the same preparation run and keep a reference input beside that run. Recreating the expected integer vector from that input gives the release builder a check that the labels alone cannot provide.

## Three ways to own the dependency

One answer I seriously consider is shipping a whole application whenever anything about the model changes. The compiler can bind the constants and the generated graph together. Testing and rollback can refer to a single application image. For a team that changes the feature extractor as often as the weights, that can be the simplest release procedure to explain to someone coming on call.

It also means paying for an application replacement when a new calibration would otherwise fit the existing computation. More importantly for my purposes, it makes a small experimental change share the operational consequences of changing all the executable code. I would want a good reason to involve that much of the boot path every time.

At the other extreme I could give each component its own download and let the device reuse whatever it already has. That is attractive when one component changes frequently and the other is expensive to move. Then I have to decide where a partial update waits, how I know that an older component is compatible, and what a reset between the two transfers should select. The compatibility table has become part of my installation logic.

A paired bundle gives me one candidate to reason about while leaving the graph in the application. I accept that an unchanged companion may travel again. In return I can reject a mixed candidate before I start replacing a working pair. If I need a new graph, I have reached the boundary of this arrangement. I would check the generated code and arrange the application transition explicitly.

## An intact file can fail twice

I separate the checks a reader makes into questions about interpretation and questions about damage. First it needs enough bounded input to recognize the envelope. Only after I know the layout can I decide which spans are covered by each integrity check. I would be especially careful with any length that comes from the download itself. A comparison that reads past the available bytes has already lost its value as a guard.

In the update path that prompted this exercise, the loader could check the header and weight data before installation and check the destination weights again after copying. I like having that second observation. If the source passes and the destination fails, I can investigate the move without asking the radio to explain a discrepancy that appeared later.

The parameter reader has a separate decision to make when the header is unusable. Keeping built-in defaults can leave the application able to start. Whether those defaults belong with the selected weights is another question. I would be cautious about calling such a start a successful model update. A fallback needs a compatible partner of its own, or a way to declare the new pair unavailable.

There is a subtle testing opportunity here. I can build a candidate with a valid checksum over the wrong parameter set. Flipping a random byte after packaging would exercise damage detection instead. Both tests deserve a place, because the mistake I most want to uncover could have happened before the checksum was ever calculated. Publisher verification is another responsibility beyond either of these tests.

## A version can lead or lag

The detail that made me revisit the ending of the update was the timing of a version save. At first nothing updated the saved version after a model download. The transfer passed its check, the device restarted and the version query still returned the old number. I fixed that by saving the new version before requesting the reset. Installing over USB skipped that code entirely, so I also added a command to set the number by hand. Followed in order, the steps still leave a gap. The caller proceeds without using the result of the save, and the next component still has work to do. The record can now run ahead of an installation as well as fall behind one.

Take a device that saves the new number and then encounters a destination error during installation. An inventory query based on the saved number can report the offered release. An operator looking only at that query might close the job and stop offering the very update the device still needs. I put that sequence in the exercise by keeping the recorded group current and failing the destination check.

Now give the installer a good destination and let the running application select the new pair. Suppose the version save failed, or never ran because the pair was installed over USB. An inventory service relying on that record could ask the device to repeat an installation that already worked. Repeating the transfer might even appear to fix the problem if the next save succeeds. It would make for a particularly confusing investigation of link reliability.

My preferred report has separate spaces for the candidate, the installation result, the pair selected by the running application and the persistent record. The application has to derive its observation from what it actually loaded. Reading the same saved version through another interface gives me two copies of the same evidence. I also need to associate that report with the current attempt so an old response cannot satisfy a new request.

## What I would ask of the next test

I wrote the C exercise as a reader of observations. It accepts synthetic verdicts for integrity and destination verification. I can hold the recorded version fixed, change the reported pair and watch the result change. I can then restore the reported pair, change the record and get a different diagnosis. That small experiment tells me whether my reporting policy preserves the distinction I care about.

A more demanding test would interrupt an installation after replacing one component and before replacing the other. I would want to know where the previous compatible pair lives, what selects it and whether the reader can still recognize it after another interrupted start. A single download file gives me no guarantee that two destination writes become visible together. The storage layout and activation procedure have to earn that guarantee separately.

I would also carry one synthetic measurement through the restarted application and compare the input bytes with the reference from preparation. If they differ, I can stop before interpreting a confidence value. If they agree, I have checked one input under one set of conditions. Measuring the quality of the model on independent examples is a much larger exercise.

The evidence I had for packaging, transfer and inference did not establish one continuous run for every offered release. I would leave a gap in that history visible. When I look at a model version now, the follow-up I find most useful is concrete. Give me a measurement, show me how the next boot encoded it, and tell me which set of weights consumed those bytes. That is a version report I can begin to investigate.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/07-model-bundle
