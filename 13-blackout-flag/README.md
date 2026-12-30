# Which events need their own slot?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Model two communication choices in a ThreadX application with a sequential host program.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [pending.c](pending.c). Look at the full ring immediately before three edges, then follow the two takes and slot reuse.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 13-blackout-flag || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror pending.c -o "$out/pending" &&
"$out/pending"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
fill -> pass
reject overflow -> pass
one notice -> pass
oldest -> pass
reuse slot -> pass
another notice -> pass
second -> pass
newest -> pass
empty -> pass
```

## Where the analogy ends

The host uses sequential calls. No ThreadX API, interrupt race, scheduling deadline, retained power, network queue acceptance or server delivery is tested.
