# What Made STM32N6 Development Feel More Like SoC Bring-Up Than Traditional MCU Programming?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](../README.md) · [Overview ADR](ADR.md)

![CPU instruction fetches, settings writes and NPU weight reads share one external NOR controller](cover.png)

*I wanted to save one setting. Could the CPU still fetch its next instruction while I wrote to the flash chip that held the code?*

On my STM32N6, the boot images and settings shared one external NOR chip. The settings had their own sector, but the same controller served both the writer and the processor fetching instructions in my early build.

I switched to running the second-stage bootloader and the application from RAM. That took care of instruction fetches. In one build an inference left the controller in a mode the settings driver didn’t expect. To understand a failed save, I had to find out where the neural network read its weights.

That trip from a reporting interval to a memory controller is what I mean by SoC bring-up. I’ve grouped these 20 articles by the question that sent me looking. If you’re following the settings problem, start with 17.

## Who was in control when the board went quiet?

**01 · [Who owns RIF configuration during STM32N6 boot?](../01-rif-ownership/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/who-owns-rif-configuration-during-stm32n6-boot-youngwook-kim-xg22c/)

An empty setup hook in the application led me back to the loader that configured access for the bus master and its target.

**02 · [Who can confirm a RAM handoff on STM32N6?](../02-ram-handoff/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/who-can-confirm-ram-handoff-stm32n6-youngwook-kim-qblhc/)

I followed the work left between the loader’s last message and the application’s first heartbeat.

**09 · [Did the application fault, or did this boot go straight to ROM DFU?](../09-boot-evidence/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/did-application-fault-boot-go-straight-rom-dfu-youngwook-kim-zyizc/)

I used reset boundaries to keep an old fault record from explaining the wrong boot.

**14 · [What can the next boot tell me about a watchdog reset?](../14-watchdog-checkpoint/ARTICLE.md)**

A saved checkpoint can tell me where a supervisor ran while leaving a stalled worker invisible.

## What survived the update?

**03 · [From a YMODEM proposal to USB DFU in an STM32N6 bootloader](../03-usb-dfu/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/from-ymodem-proposal-usb-dfu-stm32n6-bootloader-youngwook-kim-3s5ac/)

I traced the update button to the USB transfer I could actually exercise.

**04 · [One staging area for USB and wireless updates on STM32N6](../04-shared-staging/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/one-staging-area-usb-wireless-updates-stm32n6-youngwook-kim-wc7xc/)

I interrupted a simulated installation to see which bytes staging protects.

**06 · [Which application came back after a HaLow firmware update?](../06-halow-ota/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/which-application-came-back-after-halow-firmware-update-youngwook-kim-hvsrc/)

I show why I’d ask the application for its version in the first session after reset.

**07 · [Which weights did the next boot actually use?](../07-model-bundle/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/which-weights-did-next-boot-actually-use-youngwook-kim-gfzzc/)

I use a model update to ask whether the selected weights and the input layout belong together.

**10 · [My firmware booted with defaults. What happened to the saved settings?](../10-config-reader/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/my-firmware-booted-defaults-what-happened-saved-settings-kim-gzrqc/)

A reader can reject a perfectly intact record if it expects a different layout.

## Whose data arrived, and when?

**05 · [Debugging Wi-Fi HaLow from DHCP to the UART ring](../05-halow-receive/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/debugging-wi-fi-halow-from-dhcp-uart-ring-youngwook-kim-i9whc/)

I followed a newline through the receive buffer after the server had already seen outbound traffic.

**11 · [A valid RS-485 reply arrived during the wrong poll](../11-bus-discovery/ARTICLE.md)**

I tried a delayed reply against the next request to see which sensor would get credit.

**12 · [What should a sensor report before its first neural result?](../12-window-fusion/ARTICLE.md)**

I tracked a rule and a neural result across two sensors with separate sample histories.

**13 · [Why I would count samples and let blackout notices merge](../13-blackout-flag/ARTICLE.md)**

I asked what would be lost if two notifications became one.

**15 · [The TCP batch arrived twice. Which time belongs to the samples?](../15-batch-time/ARTICLE.md)**

I dropped an acknowledgement in a simulation and followed the same samples through a second delivery.

## Where could I put the next byte?

**17 · [Why I chose load and run over XIP to save settings on a flashless STM32N6](../17-xip-load-and-run/ARTICLE.md)**

An early startup failure showed me how a flash mapping could disappear. I used that lesson to plan for an indirect write.

**18 · [Which SRAM bank should hold the next input on an STM32N6?](../18-axi-memory/ARTICLE.md)**

The application ran in AXISRAM1. The network compiler put its input in AXISRAM5. When could the CPU safely reuse that space?

**20 · [I moved the weights to PSRAM. What had to change on an STM32N6 without a CPU MMU?](../20-no-cpu-mmu/ARTICLE.md)**

I traced the generated references that had to follow the weights from NOR to PSRAM, then compared them with the address a Linux driver gives a device.

## What would convince me that inference worked?

**16 · [I can test an INT8 pipeline before I have an accuracy number](../16-int8-contract/ARTICLE.md)**

I worked out four input bytes by hand so I could check preprocessing before evaluating accuracy.

**08 · [The weights reached PSRAM. Why was the NPU still waiting?](../08-psram-completion/ARTICLE.md)** · [LinkedIn original](https://www.linkedin.com/pulse/weights-reached-psram-why-npu-still-waiting-youngwook-kim-tki5c/)

The CPU could read the weights. I still had to check the accelerator’s cache setup and the path back to the waiting thread.

**19 · [My STM32N6 inference was waiting. Had the CPU actually gone to sleep?](../19-npu-clocks/ARTICLE.md)**

I traced a wait to a ThreadX semaphore. Sleep and clock gating remained possibilities that needed separate evidence.

I’d go back to the build that shared NOR and try one more round. Save an interval, run inference and save a different interval. Before restarting, I’d check the NOR mapping and run inference again. Could the accelerator still read its weights? Only then would I restart and check which interval came back. A reset right after the second save could hide the very problem I was looking for.
