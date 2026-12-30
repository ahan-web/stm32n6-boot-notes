# Which RS-485 responder owns this sample?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Discover two fictional slave identifiers in a shared request stream.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [probe.c](probe.c). Trace the late reply through poll_node and inspect both counts after the zero reading.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 11-bus-discovery || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror probe.c -o "$out/probe" &&
"$out/probe"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
silence -> ignored
discover B -> accepted
late B for A -> ignored
bad check -> ignored
discover A -> accepted
wrong request -> ignored
short frame -> ignored
poll B -> accepted
```

## Where the analogy ends

The frame is already decoded. A zero sender in the fixture represents silence. No serial timing, electrical behavior, CRC computation or duplicate device resolution is simulated.
