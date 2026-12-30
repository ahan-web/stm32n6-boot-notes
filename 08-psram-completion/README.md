# What ended the NPU wait?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Replay a synthetic startup trace for a move to PSRAM on STM32N6.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [trace.c](trace.c). Compare the last two traces and then move ROUTE across START.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 08-psram-completion || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror trace.c -o "$out/trace" &&
"$out/trace"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
copy only -> incomplete
early copy -> bad order
cache absent -> bad order
route late -> bad order
old event -> bad order
wake only -> timeout
job done -> complete
```

## Where the analogy ends

Events stand for verified milestones. There is no cache model, interrupt controller, clock measurement or accelerator execution. The ordering is a teaching contract, not a device startup recipe.
