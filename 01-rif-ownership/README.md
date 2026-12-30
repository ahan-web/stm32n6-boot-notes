# Who Owns RIF Configuration Across Boot Stages?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A configuration routine can outlive its caller. This STM32N6 note follows one Resource Isolation Framework (RIF) policy from the first bootloader through the second bootloader to the application. A small C program makes the handoff testable on a host.

## Reading order

1. Read [the decision record](ADR.md) for the gap between an early design and the startup calls. Compare three ways to divide the work between the loaders.
2. Run [ownership.c](ownership.c). Start at `main`, follow the only call to `ssbl_configure`, then inspect `can_submit` to see why each request passes or fails.
3. [The LinkedIn draft](LinkedIn.md) tells the shorter version.

## Build and run

From the repository root on a POSIX host with a C11 compiler and `mktemp`, run the following commands. The executable goes in a temporary directory.

```sh
cd 01-rif-ownership
out=$(mktemp -d) || exit 1
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
   -Wstrict-prototypes -Wformat=2 -O2 ownership.c -o "$out/ownership" &&
"$out/ownership"
```

The exit status is zero when all seven observations match. A mismatch prints `(unexpected)` and produces a nonzero exit status.

| Probe | Expected | Why |
| --- | --- | --- |
| FSBL before setup | DENY | No policy has been installed. This is a hypothetical probe. |
| SSBL first use | ALLOW | Both ends are configured and the engine has the expected CID. |
| App after the jump | ALLOW | The App sees the same policy. |
| App with missing mailbox rules or a different CID | DENY in each case | The software check refuses to submit. |
| App with a Non-secure or unprivileged request | DENY in each case | The request fails a mailbox requirement. |

Each fault starts from a fresh copy. Try changing only the engine's privilege in `ssbl_configure` and predict which two successful probes will fail.

## Where the analogy ends

The CPU executes the startup code. A fictional engine is the bus master for this transfer. Its attributes say nothing about the CPU's own access. The target is a fictional mailbox peripheral.

In the RIF secure controller (RIFSC), the [RIMC master API](https://github.com/STMicroelectronics/stm32n6xx-hal-driver/blob/v1.4.0/Src/stm32n6xx_hal_rif.c#L256-L309) configures a compartment identifier (CID), security and privilege. The [RISC target API](https://github.com/STMicroelectronics/stm32n6xx-hal-driver/blob/v1.4.0/Src/stm32n6xx_hal_rif.c#L357-L407) sets security and privilege. It takes no CID. The worker check is a rule of this example. The HAL uses [encoded CID constants](https://github.com/STMicroelectronics/stm32n6xx-hal-driver/blob/v1.4.0/Inc/stm32n6xx_hal_rif.h). The host uses symbolic roles.

RISAF protects memory regions and is outside this peripheral example. The program calls no HAL functions. It assumes an idle engine during setup and preserved state at the jump. It models neither register locks nor reset defaults, clock dependencies, actual bus faults or timing. A hardware review would need to verify the boot path, trusted execution context, write permissions, readback and reset behavior on the chosen device.
