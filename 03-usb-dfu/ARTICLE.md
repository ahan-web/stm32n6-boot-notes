# From a YMODEM proposal to USB DFU in an STM32N6 bootloader

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![USB DFU host transfer, SSBL staging and the separate image copy on the next boot](cover.png)

*A surviving flag made a discarded design look alive. I followed the button, the host tool and the reset to find out which transfer I could actually test.*

## A flag with a convincing name

I found a flag for YMODEM in the USB serial code. A transmit routine consults it before sending output. There are comments about receiving a packet and preparing for a file transfer. If I were looking for the right terminal program to use with this bootloader, those clues would be enough to send me shopping for a YMODEM sender.

What I wanted next was a place where the receiver actually took control. Who sets the flag, starts a session, accepts the file and tells the rest of the loader what arrived? The flag starts clear. I could follow the code that consults it, but I could not trace an active YMODEM exchange through the startup path I was reviewing.

My decision record helped. It describes an earlier proposal involving YMODEM over a serial interface and an operating system in the second stage bootloader, or SSBL. It also records the decision to use USB Device Firmware Upgrade, usually shortened to DFU, in a bare metal loader.

YMODEM had got further than a proposal. I had written a receiver with packet checks, retries and error counters. It silenced log output while a file was in flight, which fits the flag I had found. The code could place an application in RAM and jump to it. Keeping that image across a reset was still unfinished, and so was a path for model data. I archived the branch and moved to DFU the same day. I have no record of a completed YMODEM transfer, so I can't compare the two on speed or reliability. For instructions on sending an application I needed to follow the selected path.

I find it useful to look at this choice from the desk of the person holding the cable. Which program should already be running on the device? What visible change tells me it is listening for an image? If the host reports that it finished, what work could still fail after I put the cable down?

## How did the receiver get there?

There are two quite different operations hiding behind the phrase “program the firmware” in this setup. I can install the bootloaders, or I can ask an installed bootloader to receive an application. Both start with files on a host. Both can end with the device restarting. They make very different assumptions about what is already present.

The procedure I traced for installing the first and second loaders uses a separate debug programming connection. In the application download procedure, the host instead looks for a USB receiver and gives it the file. The SSBL contains the callbacks that erase storage, handle writes and arrange for the next boot to do something with the result.

That distinction changes my first troubleshooting step. Imagine a fresh device on which the receiver has never been installed. I can hold a button and repeat the application download all afternoon without causing the missing SSBL to run its button logic. I need to establish how that loader was provisioned before interpreting the absence of its USB interface.

At the other extreme, suppose the application is broken but both loaders work. Keeping a receiver in the application would give me access to all its usual services when things go well. In this particular failure I would have to get those services running before I could use them to repair the application. I prefer the receiver in the SSBL for precisely that case.

This argument has a limit. Damage to the SSBL itself changes the problem again. I would keep the separate programming procedure available and document which image it restores. A successful application download tells me little about whether I could reinstall the receiver from scratch.

## What pressing the button selects

I expected to be able to start reading at the button test. A little earlier in startup there is already a decision about an update. If a download is pending, the SSBL first tries to apply it. A successful application of that work leads into loading the application. On failure the code keeps the pending information and can reach the button window.

That means I would record whether the previous attempt left work behind before comparing two button tests. One run may have taken a legitimate path into the application before the button could make any difference. For the small experiment below I explicitly start without older work. That keeps the result of the selection test interpretable.

The button logic itself cares about an observed release and a qualified press. There is a short opportunity to make the selection. Once selected, the loader prepares for writing, takes down its serial USB interface and starts the DFU interface. A host that had the serial connection open now has a discovery problem. The object it was talking to has changed roles.

I would separate the observations on the host as well. Did I lose the previous interface? Can I find the intended receiver? Can I start the transfer? Disappearance alone is weak evidence. Unplugging the cable could produce a very convincing disappearance. Finding the new interface gives me a reason to attempt a download, though the storage operations are still ahead.

One other detail would matter if I were writing an operator guide. The wait described in the early decision record differs from the wait in the implementation. I had lengthened it while debugging so that a timeout reset couldn't pass for a failed transfer. I would check the build used for the test before promising how long someone has to finish the host side. A design record is a useful place to find the choice and a risky place to maintain a live operating procedure.

## What I give up by leaving the serial interface

There is a reasonable case for the earlier proposal. Someone with a working serial session and a suitable sender already has a way to communicate with the loader. A file mode on that same connection could spare the operator the effort of finding a new interface. On a system where serial access is the only dependable service channel, I would take that advantage seriously.

I would then have to specify when the text conversation ends. What happens to a diagnostic message generated halfway through the file? How does the sender know the receiver has entered the right mode? What happens after a cancelled session? The surviving transmit guard illustrates one piece of that problem. It shows where output might be suppressed without settling the rest of the session rules.

For this path I like having the change of interface visible outside the loader. I can ask a host tool to look for the receiver before I ask it to send the application. The cost shows up in handling disconnects, finding the new interface and deciding how to report a device that never appears. Someone still has to own that transition.

The choice of USB interface also leaves the loader with very concrete work. It has to interpret requests, prepare storage and report failures. Selecting a file transfer protocol does little to settle what a successful storage operation should mean to the person waiting for a new application.

## A readback answers a narrower question

The host said it had failed to erase. My first trace on the device showed the address command and no erase command, so I wrote down that the erase had probably never been sent. A few days later the same kind of trace showed an erase arriving and succeeding. I had to go back and revise my note. The device code had changed in that period too, including a cache fix and a workaround for the host tool, so I can't say which difference mattered. With a second tool I erased, wrote and read back an identical file. The loader went on to copy the application and reach the jump. That gave me a working device path and left the first tool's failure unexplained.

In a test plan I would put the storage result near the front. USB discovery and the start of a session can both succeed even if the first useful write then fails. A test that ends at discovery would give the same answer for a working device and for this failure.

The comparison is a stronger test of the bytes available at the location read back. It still leaves open what happens to them later. The application download invocation I reviewed sends the file and requests departure from the transfer path. I could not identify an automatic byte comparison in that invocation. I would only mark readback as performed for a run with evidence of the comparison itself.

At the device end, the completion callback records pending work, including a type and a length, and requests a reset. The next boot has to read that information and carry out the copy. If the destination cannot be prepared, an entirely accurate report of a successful transfer can sit next to an equally accurate report of a failed installation.

## A test that ends before application startup

I turned that last pair of reports into a small host exercise. It starts by asking to install the receiver itself. That sends the case to a separate programmer. Switching the target to the application without selecting the receiver gives ordinary startup. Selecting the receiver while leaving the write unsuccessful gives the first transfer error.

Then I advance the record a little at a time. A successful write with no pending record earns a diagnosis of its own. Once the record exists, I can say the installer has work waiting. I still have no observed result from the next boot. These intermediate cases are artificial snapshots intended to show exactly which observation each claim needs.

For the next trial I supply evidence of a subsequent boot and a failed destination copy. Finally I let the copy succeed. The sender has exactly the same history in both trials. A host tool that reports only its own part of the transaction would have no basis for telling them apart.

I stop the program there. The last result means the application was applied in the exercise. To answer whether the new application ran, I would look for a signal produced by that application and associate it with the attempt. That check deserves its own place in an acceptance procedure, especially if the previous application could still produce familiar output.

When I return to the old YMODEM flag now, I have a specific use for it. It is a reminder to look for both participants in a transfer. The host procedure tells me what it offers. The startup path tells me who can accept it. Following the reset tells me when I can finally ask for evidence that the installation finished.

https://github.com/ahan-web/stm32n6-embedded-ai-architecture/tree/main/03-usb-dfu
