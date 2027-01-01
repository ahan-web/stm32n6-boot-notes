# STM32N6 Embedded AI System Architecture

**The download finished. Which weights and preprocessing settings did the next boot use?** The [07 host example](07-model-bundle/README.md) shows how three problems can still surface after transfer.

| Evidence in [pair.c](07-model-bundle/pair.c) | Result |
| --- | --- |
| The saved version advanced, but the destination check failed | `apply failed` |
| The copy passed, but startup reported the old pair | `unconfirmed` |
| Startup reported the new pair, but the version save failed | `record stale` |

The [recovery replay](cases/update-recovery/README.md) keeps the previous pair available and switches only after both parts pass verification. All **40 interruption cases across 8 synthetic paths** ended in the same stored state as their uninterrupted controls on a host. [State transitions](cases/update-recovery/spec.md) · [C11 source](cases/update-recovery/replay.c) · [Tests](cases/update-recovery/tests/test_replay.c)

Follow the evidence from [07 · active pair](07-model-bundle/README.md) to [08 · job completion](08-psram-completion/README.md) and [14 · surviving checkpoints](14-watchdog-checkpoint/README.md). Each exercise answers a separate question.

What happens when the processor fetches instructions, a driver saves a setting and the NPU reads weights through the same external flash controller? That question connects these 20 articles on boot, updates, sensor data and inference. The cover shows the shared controller. [Article 17](17-xip-load-and-run/ARTICLE.md) explains the later move to PSRAM on a separate interface and its cost in memory and startup work.

[Series overview in English](00-overview/ARTICLE.md) · [한국어 시리즈 개요](00-overview/ARTICLE.ko.md) · [Overview cover](00-overview/cover.png) · [Overview ADR on shared flash handoffs](00-overview/ADR.md)

[![The CPU, settings driver and NPU share a controller for external NOR access](00-overview/cover.png)](00-overview/ARTICLE.md)

## Articles and host examples

The overview groups the articles by engineering question. For the flash settings problem, start with [17](17-xip-load-and-run/ARTICLE.md). For a first experiment, try [01](01-rif-ownership/README.md) and follow one access policy across two bootloaders and the application.

Each topic links to a build guide and a small C11 program you can run on a host. The examples use synthetic inputs to test specific decisions. Hardware behavior and timing need separate verification on the target.

| No. | Topic | English | 한국어 | Cover | Host example |
| --- | --- | --- | --- | --- | --- |
| 01 | RIF ownership across boot stages | [Article](01-rif-ownership/ARTICLE.md) | [한국어](01-rif-ownership/ARTICLE.ko.md) | [PNG](01-rif-ownership/cover.png) | [Guide](01-rif-ownership/README.md) · [ownership.c](01-rif-ownership/ownership.c) |
| 02 | Confirming a RAM handoff | [Article](02-ram-handoff/ARTICLE.md) | [한국어](02-ram-handoff/ARTICLE.ko.md) | [PNG](02-ram-handoff/cover.png) | [Guide](02-ram-handoff/README.md) · [handoff.c](02-ram-handoff/handoff.c) |
| 03 | From YMODEM to USB DFU | [Article](03-usb-dfu/ARTICLE.md) | [한국어](03-usb-dfu/ARTICLE.ko.md) | [PNG](03-usb-dfu/cover.png) | [Guide](03-usb-dfu/README.md) · [dfu.c](03-usb-dfu/dfu.c) |
| 04 | Shared staging for USB and wireless updates | [Article](04-shared-staging/ARTICLE.md) | [한국어](04-shared-staging/ARTICLE.ko.md) | [PNG](04-shared-staging/cover.png) | [Guide](04-shared-staging/README.md) · [staging.c](04-shared-staging/staging.c) |
| 05 | Wi-Fi HaLow reception and the UART ring | [Article](05-halow-receive/ARTICLE.md) | [한국어](05-halow-receive/ARTICLE.ko.md) | [PNG](05-halow-receive/cover.png) | [Guide](05-halow-receive/README.md) · [receive.c](05-halow-receive/receive.c) |
| 06 | Confirming an application update over HaLow | [Article](06-halow-ota/ARTICLE.md) | [한국어](06-halow-ota/ARTICLE.ko.md) | [PNG](06-halow-ota/cover.png) | [Guide](06-halow-ota/README.md) · [ota.c](06-halow-ota/ota.c) |
| 07 | Pairing model weights with preprocessing | [Article](07-model-bundle/ARTICLE.md) | [한국어](07-model-bundle/ARTICLE.ko.md) | [PNG](07-model-bundle/cover.png) | [Guide](07-model-bundle/README.md) · [pair.c](07-model-bundle/pair.c) |
| 08 | PSRAM copies and NPU completion | [Article](08-psram-completion/ARTICLE.md) | [한국어](08-psram-completion/ARTICLE.ko.md) | [PNG](08-psram-completion/cover.png) | [Guide](08-psram-completion/README.md) · [trace.c](08-psram-completion/trace.c) |
| 09 | Early application faults and ROM DFU | [Article](09-boot-evidence/ARTICLE.md) | [한국어](09-boot-evidence/ARTICLE.ko.md) | [PNG](09-boot-evidence/cover.png) | [Guide](09-boot-evidence/README.md) · [epochs.c](09-boot-evidence/epochs.c) |
| 10 | Saved settings and fallback to defaults | [Article](10-config-reader/ARTICLE.md) | [한국어](10-config-reader/ARTICLE.ko.md) | [PNG](10-config-reader/cover.png) | [Guide](10-config-reader/README.md) · [reader.c](10-config-reader/reader.c) |
| 11 | Matching RS-485 replies to requests | [Article](11-bus-discovery/ARTICLE.md) | [한국어](11-bus-discovery/ARTICLE.ko.md) | [PNG](11-bus-discovery/cover.png) | [Guide](11-bus-discovery/README.md) · [probe.c](11-bus-discovery/probe.c) |
| 12 | Sensor history before the first neural result | [Article](12-window-fusion/ARTICLE.md) | [한국어](12-window-fusion/ARTICLE.ko.md) | [PNG](12-window-fusion/cover.png) | [Guide](12-window-fusion/README.md) · [windows.c](12-window-fusion/windows.c) |
| 13 | Counting samples and merging blackout notices | [Article](13-blackout-flag/ARTICLE.md) | [한국어](13-blackout-flag/ARTICLE.ko.md) | [PNG](13-blackout-flag/cover.png) | [Guide](13-blackout-flag/README.md) · [pending.c](13-blackout-flag/pending.c) |
| 14 | Watchdog checkpoints after reset | [Article](14-watchdog-checkpoint/ARTICLE.md) | [한국어](14-watchdog-checkpoint/ARTICLE.ko.md) | [PNG](14-watchdog-checkpoint/cover.png) | [Guide](14-watchdog-checkpoint/README.md) · [checkpoint.c](14-watchdog-checkpoint/checkpoint.c) |
| 15 | TCP retries and sample timestamps | [Article](15-batch-time/ARTICLE.md) | [한국어](15-batch-time/ARTICLE.ko.md) | [PNG](15-batch-time/cover.png) | [Guide](15-batch-time/README.md) · [batch.c](15-batch-time/batch.c) |
| 16 | Checking an INT8 input pipeline | [Article](16-int8-contract/ARTICLE.md) | [한국어](16-int8-contract/ARTICLE.ko.md) | [PNG](16-int8-contract/cover.png) | [Guide](16-int8-contract/README.md) · [vector.c](16-int8-contract/vector.c) |
| 17 | Choosing RAM execution for settings writes | [Article](17-xip-load-and-run/ARTICLE.md) | [한국어](17-xip-load-and-run/ARTICLE.ko.md) | [PNG](17-xip-load-and-run/cover.png) | [Guide](17-xip-load-and-run/README.md) · [save.c](17-xip-load-and-run/save.c) |
| 18 | Choosing an SRAM bank for network input | [Article](18-axi-memory/ARTICLE.md) | [한국어](18-axi-memory/ARTICLE.ko.md) | [PNG](18-axi-memory/cover.png) | [Guide](18-axi-memory/README.md) · [placement.c](18-axi-memory/placement.c) |
| 19 | CPU sleep and NPU completion | [Article](19-npu-clocks/ARTICLE.md) | [한국어](19-npu-clocks/ARTICLE.ko.md) | [PNG](19-npu-clocks/cover.png) | [Guide](19-npu-clocks/README.md) · [completion.c](19-npu-clocks/completion.c) |
| 20 | Moving weights without a CPU MMU | [Article](20-no-cpu-mmu/ARTICLE.md) | [한국어](20-no-cpu-mmu/ARTICLE.ko.md) | [PNG](20-no-cpu-mmu/cover.png) | [Guide](20-no-cpu-mmu/README.md) · [weights.c](20-no-cpu-mmu/weights.c) |
