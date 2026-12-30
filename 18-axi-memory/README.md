# When can the CPU reuse an NPU input buffer?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Test the next buffer against both the application image and a generated allocation.

## Reading order

1. Read [the decision record](ADR.md) for the constraints and alternatives.
2. Open [placement.c](placement.c). Trace the CPU and NPU routes in reachable. Then compare the last two cases. The same slots become available exactly at release.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 18-axi-memory || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror placement.c -o "$out/placement" &&
"$out/placement"
```

Expect the following output and exit status zero. A failed expectation returns one.

```text
separate staging -> shared bank
CPU path closed -> unreachable
image overlap -> collision
input padding -> collision
adjacent slots -> shared bank
early reuse -> collision
after release -> clear
```

## Where the analogy ends

Slots and lifetime steps are synthetic half-open intervals. The bridge switch represents cross-interconnect reachability. A shared bank is a legal placement with possible competition. The program checks reservations, so even the resident image counts. It cannot predict simultaneous transactions, interleaving, permissions, cache behavior or bandwidth.
