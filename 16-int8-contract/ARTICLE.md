# I can test an INT8 pipeline before I have an accuracy number

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Four reference bytes test INT8 input compatibility while accuracy requires independently labeled examples](cover.png)

*Four hand-calculated bytes helped me decide which deployment questions I could answer without a labeled evaluation.*

## What would make me stop before inference?

If I gave a desktop preparation script and an embedded application the same few measurements, I would expect them to agree on what the network should receive. I can ask that question before I know anything about the correct class of the measurements. In fact I would choose some fairly unnatural measurements for the first comparison.

I want values that make it easy to see if two features have traded places. I want a value just below a center, another just above it and a pair far enough out to reach the limits of the integer representation. I would like to predict the result of every operation with a pencil. A representative afternoon of sensor data might be much less convenient for this particular job.

While I was working on an INT8 deployment path for STM32N6, the first inference never came back. The converter, the runtime, the input layout and the location of the weights had all changed around the same time. I replaced the candidate model with a small dense network that matched the input layout the firmware expected. I wasn't asking it to be right. I was asking it to finish. It did finish, in a build that also repaired the accelerator's cache setup, so I can't credit the smaller model with the recovery. It left me with a network that could return a confident answer and no evidence about how often that answer deserved the confidence.

I wanted a small test that would fail in a useful place, before the first multiply, if the two ends disagreed about the input. I also wanted the test to have a very clear stopping point. Someone reading the results should be able to see exactly why a passing run still leaves the accuracy question open.

## Four values with no class label

I made up a layout with two steps in time and two features at each step. The first feature has a center of four and the second a center of ten. I subtract the appropriate center, divide the difference by two, discard any fractional part toward zero and limit the result to the signed eight bit range. This rounding rule belongs to the example.

For the first step I supplied four and five. The centered differences are zero and negative five. After division I expect zero and negative two. For the next step I supplied eleven and twelve. The differences are seven and two, so I expect three and one. I wrote those four expected values directly into the test.

I could have generated the expected vector by calling the encoder once and saving its output. That would be a convenient way to detect a future change in behavior. It would also preserve any mistake already in the encoder. For a vector this small I prefer having a second route to the answer that I can explain without reading the implementation.

The odd negative difference is intentional. A person who rounds down will get a different answer from a person who truncates toward zero. Both may describe their calculation casually as dividing by two. In a deployment comparison I would want the actual rounding convention used in preparation and the one used at the target boundary written out in terms of examples like this.

My second vector goes past both ends of the signed range. It also puts a small difference on each side of zero. I expect the large values to stop at the limits and both small differences to become zero. A conversion that narrows the value too early can lose the information needed to decide which limit should have applied.

## The right length in the wrong order

I gave the test a candidate layout with one step and four features. It has exactly the same number of elements as my intended input. The checker refuses it before doing any arithmetic. If I had compared only the size of the buffer, I could have spent the rest of the investigation trying to explain a difference in the network output. I had already met a less tidy version of this problem. I widened the input on the device, and the script that packaged the normalization values with the weights still used the old number of features. I corrected it and made the script stop when the two numbers disagree. I have no record of a mismatched package reaching a device.

There is a more subtle failure when the shape stays exactly the same. I exchange the two features inside each step and leave their centers where they were. The encoder can run to completion. It produces four perfectly representable values. Comparing them with the original reference exposes the disagreement right where the feature order first matters.

I also ask the checker to reject an unsigned input description and deliberately compare a good input against the wrong expected vector. A test harness that accidentally compares an output buffer with itself can make a long sequence of experiments look wonderfully stable.

There is a choice about how far to take these hand calculations. I would keep a small set around the boundaries where implementation choices are likely to differ. For larger windows I would switch to independently generated reference vectors and retain the information needed to reproduce them. I would include the feature order, units, timing convention and exact parameter set that went into each reference.

## Moving the comparison through the network

Once the input agrees, I would take a single controlled example through the next available execution paths. I would begin with the model used during preparation and establish how I am obtaining its evaluation output. I would then look at the converted representation and finally at the result from the target. The useful observation is the first boundary where the answers part company.

I would decide in advance which comparisons should be exact. Two implementations of the same specified integer encoding can often be compared element by element. A floating point reference and a quantized computation present a different question. I would want to understand their scales and the meaning of the outputs before choosing a tolerance or interpreting a difference.

Comparing only the winning class is appealing because the result is easy to explain. It can also hide substantial differences in the scores. A case with a large gap between the leading classes may keep its winner through several preprocessing mistakes. A close case may change its winner after a small numerical change. I would keep the underlying values long enough to understand both situations.

The choice of model matters too. A small reference network can help demonstrate that conversion, memory placement, execution and result handling can work together for that network. A production candidate with a different graph or different operations deserves its own compatibility run. I would be wary of carrying a successful result across that change simply because both models use signed integer inputs.

## Where a label finally matters

None of the four numbers in my first vector came with a claim about the world. I decided what the encoding should be by specifying a calculation. Accuracy requires a different source of truth. I need examples whose outcomes are known independently of the pipeline I am evaluating and a reason to believe those examples address the intended use.

For a time series I would start with the way observations become labeled windows. If a label is shifted relative to the samples, I want to know what physical or annotation delay that shift is intended to represent. I would inspect cases near transitions by hand. A pipeline can implement an offset perfectly and still be answering a question about the wrong moment.

I would also decide how to separate training and evaluation material before creating large numbers of overlapping windows. Two windows next to each other can share most of their observations. Letting one teach the model and the other stand in for an independent test can give me an overly comfortable view of generalization.

A split by recording period may be useful when I care about performance on future observations. A split by source may matter more if I want to know how the model handles a new instrument. I would choose the split to match the claim and inspect the actual membership of the resulting groups. Finding a splitting option in a script tells me little about which data a particular run used.

Synthetic examples can be useful for exercising uncommon paths and may have a role in training. I would keep their origin visible and reserve an independent set of real observations for claims about real performance. I would also keep the material used to choose preprocessing parameters and tune thresholds separate from the final evaluation.

## Two results I would report separately

For a deployment check I would name the exact model and preprocessing pair, the tested execution paths, the vectors compared and the observed differences. If the target completed an inference and the application consumed the result, I would record that as an execution outcome. I would be happy to have that evidence even on a day when I had no evaluation labels.

For an accuracy report I would want the population, the label procedure, the separation between development and evaluation, the decision rule and the counts behind each metric. I would look at which errors matter for the intended application and how much independent evidence supports each class. An individual confidence value has no way to supply that information.

The companion C program stops at the input. It compares the hand calculations, checks saturation and rejects the incompatible cases. It never loads weights or runs an accelerator. I can use it to demonstrate the kind of mismatch I would like to catch early, and I can change a single expected value to verify that the test will complain.

That is why I like starting with four bytes. I know how to calculate them, I know what a disagreement would mean and I know exactly which question remains when they match. The next time someone shows me a successful inference, I can ask about the input comparison and the independent evaluation as two useful results, each with its own evidence.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/16-int8-contract
