# My firmware booted with defaults. What happened to the saved settings?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A flash configuration reader checks layout, integrity and grid capacity before applying saved rows and columns or both defaults](cover.png)

*I use a five-byte display configuration to explore a compatibility problem that gets harder to see when fallback works well.*

## The most successful looking failure

A device comes back after a firmware update and begins doing something sensible. Its reporting interval is reasonable, its sampling behavior looks familiar and there is nothing obviously wrong with startup. The person who set a different interval yesterday has a much better chance of noticing the problem than the person watching the boot messages today.

I like this example because the more carefully I choose the defaults, the harder it can be to tell that the reader rejected anything. I need those defaults. Starting with an arbitrary collection of bytes from persistent storage would be a terrible way to discover that a format changed. I also need a way to explain why the device chose the values it is using.

While working through configuration handling on STM32N6, I found two questions that were particularly easy to mix together. Could the running firmware interpret the record it found in flash? Could the running firmware reliably write a replacement under the conditions that existed after startup? Either problem can send me back to the same familiar settings on the next boot.

I decided to give the reader a little world of its own first. I wanted to be able to exercise an old version, damaged bytes and a completely intact but unacceptable value without erasing anything. A tiny display grid turned out to be a useful stand-in for a configuration with several fields that have to agree.

## Why I chose a grid

My invented display has room for a limited number of cells. A record says how many rows and columns the user wants. I can inspect either dimension by itself and find it reasonable while their product exceeds the available space. This lets me ask a question that is easy to miss when every field has a separate range check.

I gave the record a family tag, a layout version, the two dimensions and a small check byte. The reader recognizes exactly one layout. The defaults describe a modest grid that fits. Every test begins with an output object containing deliberately unhelpful values, so a branch that forgets to populate the output has a good chance of being caught.

The check byte is just the low part of a sum. I chose it so a reader can change a dimension, work out the required adjustment and see two different rejection paths without a separate utility. It is weak enough that swapping the dimensions leaves the sum unchanged. I would keep that weakness in mind before drawing any conclusion about storage protection from this exercise.

In the flash configuration that prompted the example, a format identifier, a version guard and a CRC served different purposes. I wanted the same distinction to be visible at the level of the reader's decisions. A CRC can help identify damage within the bytes it covers. The firmware still needs to decide whether it understands those bytes and whether it can use the resulting values together.

## The order of rejection is observable

I put a short record in front of the reader before I try any interesting field values. Until I have established the extent of the input, even asking about the tag can be an invalid access. In this fixed layout I can insist on the exact size. A reader with optional extensions would need a more careful account of which prefix is safe and which lengths it trusts.

After the family check comes the version. Imagine that an older writer used one of the dimension bytes for a display mode. The number might happen to be a plausible column count. A successful integrity check over that older layout could give me complete confidence that I had recovered the exact byte that I was about to misinterpret.

I reject that version before trying to use the current layout's checksum rule. This has a consequence worth stating in the diagnostics. A damaged version byte may also lead to a version rejection. The result describes the first check that failed. I cannot infer from it that someone definitely ran an old firmware release on this device.

The last two cases in the program use the same oversized dimensions. In the first I change a byte and leave the sum alone. In the second I adjust the sum to agree with the new contents. Only the second reaches the capacity check. If I tested corruption by changing bytes at random, I could easily go a long time without exercising that final branch.

I also check both output fields every time. A reader can get the reason exactly right and still leak a partially decoded value into the configuration. Suppose it writes the new row count before discovering that the column count is unusable. The caller might see a combination that belongs to neither the stored record nor the intended defaults. Checking just the return value would miss it.

## What I would preserve on a downgrade

There are several reasonable ways to handle a layout the current reader does not understand. My example leaves the stored bytes alone and runs from a complete set of defaults in memory. That gives me a simple boot policy. It also gives a later reader a chance to recover the original settings if the device returns to firmware that knows their meaning.

Automatically saving defaults on the first rejection would make subsequent boots quieter. It would also destroy evidence that might have told me whether I was dealing with an unsupported layout or a failed write. On a temporary downgrade it could turn a reversible compatibility problem into permanent loss of a user's preferences. I would treat that write as a separate policy decision.

A migration reader is attractive when a change is easy to explain. If a field moves from one unit to another, I can specify a conversion, decide how to handle values near the limits and write examples for both directions that I intend to support. I need to know which old layouts actually existed and what their writers allowed.

The cost grows when several generations remain in use. Every conversion becomes another path I need to test with old records, including ones that were legal under assumptions the current application no longer makes. I would keep a small set of independently constructed examples for each supported layout. Building every old fixture with today's writer would give me very little protection against forgetting yesterday's rules.

I applied the simple policy to my own settings record. When I added one field, I raised the layout version, and the reader now rejects every record with an older one. It falls back to defaults and leaves the stored bytes alone. That protection lasts only until something is saved. A save writes the whole active structure, so saving even one changed setting after the fallback would replace the old record with one that includes the defaults. A test that stops at reading would never show it.

Individual field recovery can also be useful. I might preserve a display preference while resetting an unrelated scheduling option. I would draw the boundary around fields whose meaning is independent. Rows and columns belong in the same decision because their product is what matters. The same question applies to settings whose relationship becomes visible only when two tasks begin to run.

## The write that happens much later

Once I trust the reader, I can ask a more specific question about a setting that disappears. Did the requested change ever reach persistent storage? A command handler can validate an input and update the live value while the storage operation still has a chance to fail. Watching the running device adopt the new interval tells me about the live value.

The STM32N6 work that led me here included a runtime flash write problem associated with a difference between the initial interface setup and a later operating configuration. The recovery account described keeping the interface at a setting where the write worked. I take that as a reason to test the write in its actual operating context. It gives me no general speed limit for another design.

I would choose a value distinguishable from the default, request a change after the application has completed its normal initialization and retain the result of the write. Then I would obtain an independent readback and finally restart through the ordinary boot path. At each point I would record the requested value, the observed value and the reader's reason when applicable.

That sequence lets me tell several stories apart. A write can fail while the old record remains perfectly usable. The record can be damaged and trigger fallback. A newly installed reader can reject a record that the previous reader would still accept. If all I save is the final interval, I may have no way to choose between them.

## A useful boot message has two parts

I want a boot report to tell me which settings became active and how the reader arrived there. For a given configuration I can usually make the second part quite small. A source such as stored or default, together with the first rejection reason, often gives me enough information to choose my next experiment without printing the settings themselves.

There is a small test I would add before calling that reporting path finished. Save the exact default values as a valid user choice. Restart and check that the source is reported as stored. Then present an invalid record and check that the same values are reported as defaults. If the source is inferred by comparing values, the two runs will look identical.

The little grid program concentrates on the reader. It has no flash driver and makes no claim about interrupted programming or write throughput. Its contribution is that I can change one byte and predict both the configuration the caller will receive and the explanation that should accompany it. That is the part I want settled before I start investigating why a real setting disappeared.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/10-config-reader
