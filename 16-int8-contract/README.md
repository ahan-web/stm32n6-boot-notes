# What can an INT8 reference vector establish?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Check a miniature input transformation before attempting to evaluate a model.

## Reading order

1. Read [the decision record](ADR.md) for the assumptions.
2. Open [vector.c](vector.c). Compute the two expected vectors by hand before looking at encode. Compare the wrong shape and swapped features.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 16-int8-contract || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror vector.c -o "$out/vector" &&
"$out/vector"
```

Expect exit status zero and the following output. A failed expectation returns one.

```text
reference -> match
limits -> match
same length -> reject
unsigned -> reject
swapped features -> reject
wrong reference -> reject
```

## Where the analogy ends

The rounding convention is invented for the exercise. There is no model execution, toolchain conversion, target run, training data or accuracy measurement.
