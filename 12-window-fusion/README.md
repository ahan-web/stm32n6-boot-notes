# Which sensor owns the last inference?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Interleave two sources while a sample rule and a slower window classifier share the display.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [windows.c](windows.c). Follow A through its failed fifth attempt and B through its first successful vote on sample five.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 12-window-fusion || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror windows.c -o "$out/windows" &&
"$out/windows"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
A1 -> rule (waiting)
B1 -> quiet (waiting)
A2 -> quiet (waiting)
A3 -> model (vote available)
B2 -> quiet (waiting)
A4 -> both (vote available)
B3 -> rule (waiting)
A5 -> model (vote available)
A6 -> model (vote available)
B4 -> quiet (waiting)
A7 -> quiet (vote available)
B5 -> quiet (vote available)
```

## Where the analogy ends

The sum is an invented classifier substitute. Only the fifth sample of A and third of B simulate failures. No neural runtime, real sensor criteria, protective action or safety evaluation is involved.
