# When can a batch leave the sender?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Model capture times and an ambiguous retry in a TCP telemetry application.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [batch.c](batch.c). Compare the two mapped ticks, then track stored and pending independently after the lost reply.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 15-batch-time || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror batch.c -o "$out/batch" &&
"$out/batch"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
hold before sync -> pass
old tick -> pass
two capture times -> pass
duplicate rows -> pass
wrong batch -> pass
partial receipt -> pass
empty receipt -> pass
matched receipt -> pass
repeated receipt -> pass
```

## Where the analogy ends

The receipt contract is a proposed exercise. No sockets, clock estimation, local time conversion, persistent receiver or exactly-once guarantee is provided.
