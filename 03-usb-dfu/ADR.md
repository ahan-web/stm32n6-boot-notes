# Selecting a USB application receiver

## Context

My early decision record describes a YMODEM proposal and the decision to use USB Device Firmware Upgrade (DFU) in a bare-metal second-stage bootloader (SSBL). A YMODEM receiver with packet checks and retries had been written. It was archived on the day DFU was chosen, before images could persist across a reset. No completed transfer was recorded, so speed and reliability play no part in this comparison. My STM32N6 boot path handles pending work before the button window. A valid selection switches USB from a serial interface to DFU. A callback records work for the next boot and requests a reset. Separate programming operations install the loaders themselves.

### Requirements and specification

The exercise begins with no older pending request. A working SSBL must accept an application without help from a running application. Leave ordinary startup available without a selection. Distinguish a failed erase or write, missing pending record, waiting for reset and the result of the next copy. Treat provisioning as a separate operation. Inputs describe observed milestones in order.

## Decision Drivers

- Preserve a way to service a device with an unusable application.
- Give the host an identifiable receiver and avoid sharing a file stream with diagnostics.
- Detect the difference between accepting bytes and completing an installation with a small boot path.

## Considered Options

| Receiver | Availability | Host and diagnostics | Remaining installation work |
| --- | --- | --- | --- |
| Archived YMODEM receiver in SSBL | Works before App startup, requires a functioning loader | Reuses serial tooling, requires file mode and rules for suppressing log traffic | Persist the image across reset, define how a finished file becomes pending and add a path for model data |
| USB DFU in SSBL | Independent of App health, requires a working USB loader | A distinct interface can be selected, but the host must follow the mode change | Integrate storage callbacks and verify the later copy independently |
| Receiver in the App | Can use existing App services, unavailable if startup fails | Can explain failures through normal diagnostics, depends on App compatibility | Can stage the same file, still needs an installer after reset |

## Decision and rationale

Use the SSBL DFU interface for the application. It can be selected before the App starts and gives the sender a recognizable change of mode. Reusing the serial stream would save the host a transition but would require both ends to agree when diagnostic traffic stops. Keep loader installation external to the receiver so the first installation has a defined path.

## Consequences

**Gains.** A completed write and an unsuccessful later copy can coexist in the report. The host can test receiver discovery separately.

**Costs.** USB mode changes need host coordination. A programming tool is still needed to provision the receiver. The model requires independent observation of the pending record and copy result.

**Revisit when** USB is unavailable, an existing serial receiver is mandatory, or the loader itself must be updated through the same connection.
