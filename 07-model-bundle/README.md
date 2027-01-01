# Which model pair became active?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A host exercise about updating STM32N6 inference assets over the air.

The download can finish in every row below. Once the offer passes format, integrity and compatibility checks, the [reader](pair.c) checks the destination, the pair reported after startup and finally the saved group. These are synthetic observations.

| Case | Destination | Startup report | Saved group | Result |
| --- | --- | --- | --- | --- |
| Record ahead of copy | Failed | Ignored | 6 | `apply failed` |
| Old pair reported | Passed | 5 | 6 | `unconfirmed` |
| Save missed | Passed | 6 | 5 | `record stale` |
| Matched pair | Passed | 6 | 6 | `active` |

Group 6 is the candidate. In the third row the new pair is already running. Repeating the transfer would address the wrong problem.

[Interrupt the update between the two saves](../cases/update-recovery/README.md) and check [which pair the next boot selects](../cases/update-recovery/spec.md). The [regression tests](../cases/update-recovery/tests/test_replay.c) also reject a report from an older boot. Continue to [08 · completion](../08-psram-completion/README.md) and [14 · reset evidence](../14-watchdog-checkpoint/README.md).

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [pair.c](pair.c). Start with the good offer and trace each independent change through inspect.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 07-model-bundle || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror pair.c -o "$out/pair" &&
"$out/pair"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
matched pair -> active
new layout -> unknown format
changed metadata -> damaged
short payload -> damaged
different graph -> incompatible
old preprocessing -> incompatible
record ahead of copy -> apply failed
old pair reported -> unconfirmed
save missed -> record stale
```

## Where the analogy ends

Integrity, destination verification and paired runtime selection are supplied observations. No flash, cryptographic verification, rollback, network transport or accuracy test runs here.
