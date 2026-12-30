# Who owns RIF configuration during STM32N6 boot?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![STM32N6 host model in which the SSBL sets the engine and mailbox policy and the application checks the inherited state](cover.png)

*An empty startup hook led me to trace the first use of a resource and test what the application inherits.*

## A breakpoint that could tell me very little

I found a call to an isolation hook in application startup. I could have put a breakpoint there and watched it fire on every trip through that path. The body of the function was empty. Even a perfect record of those calls would have told me nothing about who set the access policy.

I checked an early architecture decision record for the Resource Isolation Framework, or RIF. It assigned RIF setup to the first-stage bootloader, or FSBL. The source still contained a routine that looked like the right one. I had a plausible explanation for the empty application hook. Perhaps the first loader had already done the work.

Two details ruled that out for the startup path I reviewed. A disabled build switch kept the setup routine out of use, and startup skipped the call. Enabling the module alone would still leave the routine unreachable from startup. I needed to follow the calls in the order the CPU would encounter them.

In the second-stage bootloader, or SSBL, startup called the isolation setup just after setting up the clocks. The function body configured bus masters and peripheral targets before the drivers that depended on them ran. Here I could point to both a caller and the operations it requested.

The source history helped explain why the earlier decision still sounded plausible. For a while both loaders configured some of the same resources. The list had outgrown the peripherals I named first, because an external memory interface also needed access to its clocks, pins and PHY. I had already written down that one boot stage should own the setup. The next day I was still adding the same entries to both loaders. Later that day I disabled the FSBL module, removed its call and kept the SSBL setup. That sequence tells me how the code reached its current form. It doesn't establish every reason for the change or what a running device retained.

## How far can boot get without the transfer?

To work through the design decision, I wrote a small C program that runs on a host. I gave it a fictional transfer engine and a mailbox peripheral. The startup calls established which stage requested configuration. I used the model to ask whether that stage was a good place to put it.

In the example, the FSBL can load the SSBL without touching the engine or the mailbox. The SSBL needs to make a transfer before it can start the application. The application needs the same kind of transfer after the jump. That places a firm deadline on the setup. If the application is supposed to install the policy, how does the SSBL make the transfer that gets us there?

I gave the SSBL authority to configure both ends. I assumed the engine stays idle during setup and that the jump preserves the policy. The application must work without permission to change it. The program can pass a structure from one check to the next without having to say anything about reset behavior on silicon.

In the diagram, follow the arrows between the boot stages to see who gets control next. Then follow the line under the second loader and the application. It connects two observations of the same policy. I want to know whether the application can use exactly what the loader used.

## The case for putting setup earlier

I could give the FSBL the whole job. That keeps the policy in one image and makes the engine available to an earlier recovery path. If loading the SSBL required this engine, that would be a strong reason to choose the FSBL. The first loader would have a transfer of its own with which to check the policy.

Under the requirements I chose, the engine would acquire its attributes before anyone needed them. A failure at first use would leave an extra handoff to examine. Did the first loader install the wrong policy, or did something happen between that setup and the first attempt to use it?

Moving the work back in the reviewed source would also mean restoring the startup call as well as enabling the module. I'd have to remove the overlapping writes in the SSBL. Otherwise, even a successful transfer in the SSBL would leave open the possibility that the second loader had silently repaired the first loader's work.

## What splitting the policy would cost

Another option is to have the FSBL configure the engine and the SSBL configure the mailbox. I would consider that split if the loaders had different rights. Each could have a narrower job, and neither would need authority over a resource assigned to the other.

The cost shows up between the two writes. The engine already has its attributes when control passes to the SSBL, while the mailbox still awaits its rules. I need a reason to believe the engine will stay idle through that interval. I also need a way to tell which versions of the two images can work together.

Imagine a change to the engine attributes that makes sense with a revised mailbox requirement. An update installs the new first loader while the second loader still carries the old requirement. I can review each half against the design it shipped with and still have a pair that fails on the first request.

I chose to let the SSBL install both halves. It already needs the engine, has the necessary authority and can check the result immediately. A reviewer can follow a change to the mailbox rule and the matching request attributes in one image. This choice still leaves a compatibility question between an older SSBL and a newer application.

## Which part of the request does the mailbox see?

The CPU runs the startup code. In my example the transfer engine issues the request on the bus. When I mark the engine's request Secure and Privileged, I'm describing what the mailbox receives from that engine. The CPU's own access to the peripheral is a separate question.

I modeled the engine with a compartment identifier, or CID, and two flags for security and privilege. On the mailbox side I used two requirements. The mailbox accepts only a Secure request from a Privileged master. I also want the software to check that the engine belongs to the worker compartment before it submits anything.

That last check belongs in the software for this example. In the STM32N6 hardware abstraction layer interface described in the public note, the RIMC master configuration takes a CID along with security and privilege attributes. The RISC peripheral target configuration takes security and privilege attributes. It has no CID argument. Adding a worker field to my mailbox would give readers the wrong idea about that interface.

The program uses symbolic roles for the compartments. The hardware abstraction layer uses encoded constants. I kept memory region protection through RISAF outside the example because the destination here is a peripheral. The program makes no hardware abstraction layer calls.

## Why removing a restriction produces a denial

The first part of the submission check asks whether the engine has the worker role and whether both mailbox restrictions are present. If any of those checks fail, the software refuses to submit. Only then does the program check whether the request itself carries both required attributes.

Consider an application that inherits the right engine attributes and a mailbox with both restrictions missing. A permissive mailbox could accept the request. Even a successful transfer would give me no evidence that the mailbox would reject a less privileged request.

That's why the missing mailbox test prints DENY. I want the application to detect a weaker policy even when its own work could get through. If I let it put the restrictions back and retry, the resulting success would erase the distinction between a correct handoff and a successful repair.

The same printed result can have a different explanation. A request from the wrong compartment fails the software check. A request from the worker compartment with the right mailbox rules but without privilege gets past that check and fails the modeled target requirement. To interpret a denial, I have to know which field the test changed.

## Seven observations from one setup call

The program begins with a zeroed policy. The first probe asks what would happen if the FSBL tried to submit at that point. It reports DENY. This is a hypothetical probe. The boot sequence I specified lets the FSBL finish its job without ever making that request.

The program calls the setup function once. The next two checks both report ALLOW, first for the SSBL and then for the application. Between those checks the program does nothing to the policy. The second success follows directly from reusing the same state. It gives me a reference case for the fault tests.

For each fault I start again with a copy of that good handoff. I clear the mailbox rules in one copy and assign the engine to the guest compartment in another. The remaining copies each lose one request attribute, first security and then privilege. All four probes report DENY.

The copies matter. If I cleared the mailbox rules and then changed the compartment on that same damaged copy, the second probe could pass its test for the wrong reason. A broken compartment check could go unnoticed because the missing mailbox rules would still block the request.

Each probe compares the result with its expectation. The program reports unexpected outcomes and returns a failure status if any observation differs. A useful exercise is to remove privilege in the setup function itself and predict the output before compiling. Both expected successes should turn into denials. The four fault cases already expect denial, so those lines alone would make the broken setup look fine.

## What I would check at the handoff

If first use failed, I would start with the SSBL setup and the attributes the engine presents. If first use succeeded and the application refused to submit, I would compare the state at those two points before any driver changed it. The second observation is valuable precisely because the application leaves a mismatch intact.

This design has a practical cost for anyone launching the application directly. Skipping the SSBL skips the only setup site. An application update alone also can't grant a new capability. I would test the supported combinations of loader and application versions whenever the requirements changed.

I would reopen the decision if a recovery path bypassed the SSBL or a reset cleared the policy. A narrower application policy would raise another issue. Preserving the boot permissions perfectly could itself violate the new requirement. In that case I'd need to define who reduces those permissions and when.

On a device I would still need to verify the actual boot path, the trusted execution context and write permissions, then read back the settings and check what survives each relevant transition. The C program has no register locks, clock dependencies or bus faults. Having one writer in the source is a software convention. Hardware enforcement remains an open question.

The public STM32N6 example includes the decision record and a host build command. Start at the single setup call in the main function, then follow the missing mailbox case through the submission check. That's where you can see exactly what an automatic retry would hide.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/01-rif-ownership
