# When can the reader use a saved grid?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A tiny flash configuration exercise with explicit fallback reasons.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [reader.c](reader.c). Inspect the output sentinel in test. Compare the last two cases with identical dimensions.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 10-config-reader || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror reader.c -o "$out/reader" &&
"$out/reader"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
saved grid -> loaded, 6 x 7
cut short -> shape, 3 x 4
other family -> shape, 3 x 4
legacy layout -> version, 3 x 4
changed byte -> checksum, 3 x 4
oversize grid -> range, 3 x 4
```

## Where the analogy ends

The example reads synthetic bytes on a host. It does not implement CRC, persistent writes, interrupted write recovery or physical flash timing.
