# Handing off a RAM image on STM32N6

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Which stage can say the App actually ran? This C11 example evaluates a boot record from the FSBL through the SSBL to the App.

## Reading order

1. Read [the decision record](ADR.md) to compare a loader message, an App witness and a combined record.
2. Run [handoff.c](handoff.c). Follow the single changes in `main` through `assess` in boot order.

## Build and run

From the repository root, use a POSIX shell with GCC and mktemp. The program runs in a temporary directory.

```sh
cd 02-ram-handoff
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror handoff.c -o "$out/handoff" &&
"$out/handoff"
```

Expected output with exit status zero follows. Any unexpected result prints an exclamation mark and makes the program exit with status one.

```text
App witness -> APP OBSERVED
FSBL copy -> SSBL LOAD FAILED
SSBL copy -> APP LOAD FAILED
stack outside policy -> INVALID VECTOR
missing entry bit -> INVALID VECTOR
loader tick active -> BUSY SOURCE
old vector table -> WRONG CONTEXT
loader evidence alone -> ENTRY UNKNOWN
```

Each fault starts with a complete record. Even an apparent App witness cannot override an earlier failed prerequisite. Removing only the witness leaves entry unknown.

## Where the analogy ends

The program moves no bytes, changes no registers and never jumps. Flags describe hypothetical observations. The checks establish neither image authenticity nor a complete validation of stack and executable ranges. A witness says nothing about sustained operation or boot time.
