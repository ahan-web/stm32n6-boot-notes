# Which boot attempt left the evidence?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Separate a ROM DFU observation from an early STM32N6 application fault.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [epochs.c](epochs.c). Follow attempts four and five together, then compare the two conflict cases.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 09-boot-evidence || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror epochs.c -o "$out/epochs" &&
"$out/epochs"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
silent port -> unknown
application marker -> app entered
fault before marker -> early app fault
next reset -> ROM DFU
stale breadcrumb -> unknown
mixed captures -> conflict
two entries -> conflict
```

## Where the analogy ends

The program neither captures an exception frame nor identifies real USB devices. Attempt identifiers and path observations are simulated. No physical reset cause is inferred.
