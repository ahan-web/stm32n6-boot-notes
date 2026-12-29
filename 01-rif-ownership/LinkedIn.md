I found a RIF setup function in the first bootloader and a call to an isolation hook in the app. I could have put a breakpoint on that hook, watched it hit and still learned nothing about who set the policy. The body was empty.

The first loader was where the early design said to look. Its setup code was still there, but the build switch was off and the call was gone. The second loader did the work just after it set up the clocks.

I kept coming back to one question. How far could I get through boot without making the first transfer?

I wrote a small C model of an STM32N6 boot sequence. In it, the first loader can do its job without the transfer engine. The second needs the engine before the app can even start. So I put both the engine settings and the mailbox rules there.

To see what I might miss, I took the mailbox rules away just as the app got control. The app refused to send. If I let the app put the rules back, the transfer could pass and I'd lose the clue I wanted most. What did the app inherit?

I can run that test on a laptop and see the effect of a bad handoff. What survives a reset on silicon is a separate question.

#STM32N6 #EmbeddedSystems
