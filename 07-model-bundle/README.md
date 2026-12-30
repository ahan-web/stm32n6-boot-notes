# Which model pair became active?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A host exercise about updating STM32N6 inference assets over the air.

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
