# From a YMODEM proposal to USB DFU

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A sender can finish while the installation is still pending. Follow an application through the STM32N6 second-stage bootloader (SSBL) and keep initial loader programming separate.

## Reading order

1. Read [the decision record](ADR.md) for the receiver options and the role of the button.
2. Run [dfu.c](dfu.c). Step through the accumulating evidence in `main` and compare it with the exits in `classify`.

## Build and run

From the repository root, use a POSIX shell with GCC and mktemp. The program runs in a temporary directory.

```sh
cd 03-usb-dfu
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror dfu.c -o "$out/dfu" &&
"$out/dfu"
```

Expected output with exit status zero follows. Any unexpected result prints an exclamation mark and makes the program exit with status one.

```text
install receiver -> SEPARATE PROGRAMMER
button skipped -> ORDINARY BOOT
erase rejected -> TRANSFER ERROR
write alone -> NO PENDING RECORD
manifestation -> AWAITING APPLY
destination failure -> APPLY ERROR
successful copy -> APPLIED
```

The last two trials share a completed transfer. Only the destination copy changes. Installing the receiver itself leaves this flow before the button test.

## Where the analogy ends

The exercise assumes no previous pending work and a known outcome for each attempted operation. It omits USB signaling, enumeration, utility exit codes, flash programming, reset behavior and application entry. A pending record is an input, never inferred from a host message.
