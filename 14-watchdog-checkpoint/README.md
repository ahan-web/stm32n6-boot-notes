# How far did the previous boot get?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Join a watchdog reset indication to the last credible checkpoint, then examine a coverage gap.

A download receipt can survive a reset. So can a checkpoint from the wrong boot. In [checkpoint.c](checkpoint.c), both `older run` and `torn write` yield `no usable record`. A credible milestone alone cannot tell you [which pair started](../07-model-bundle/README.md) or [whether the job completed](../08-psram-completion/README.md).

[Replay a stale report and a missed save](../cases/update-recovery/README.md) and follow the [state transitions](../cases/update-recovery/spec.md). The [repair test](../cases/update-recovery/tests/test_replay.c) checks that both fault flags remain set after successful repair.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [checkpoint.c](checkpoint.c). Compare the manual restart with the older run, then inspect the two mask tests after the loop.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 14-watchdog-checkpoint || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror checkpoint.c -o "$out/checkpoint" &&
"$out/checkpoint"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
manual restart -> other reset
lost record -> no usable record
torn write -> no usable record
older run -> no usable record
only startup -> last start
sample recorded -> last sample
send recorded -> last send
supervisor alone -> eligible
worker alone -> blocked
```

## Where the analogy ends

The program supplies reset and retention evidence. It implements no physical watchdog, deadlines, reset recovery, atomic writes or timing measurements.
