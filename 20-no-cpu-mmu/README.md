# Which copy of the weights will the device read?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Check the identity and contents of a synthetic constant pool. Then follow a separate Linux driver example through a page move and a device read.

## Reading order

1. Read [the decision record](ADR.md) for the constraints and alternatives.
2. Open [weights.c](weights.c). In mcu, keep both copies readable and change the generated pool. In linux_copy, follow the stable user reference, the kernel copy and the lifetime of its DMA mapping.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 20-no-cpu-mmu || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror weights.c -o "$out/weights" &&
"$out/weights"
```

Expect the following output and exit status zero. A failed expectation returns one.

```text
regenerated pool -> match
old NOR reference -> equal bytes, stale pool
header copied -> wrong payload
MPU read-only -> CPU write denied
NPU path closed -> unreachable
migration and DMA -> match
mapping failed -> unreachable
early unmap -> expired mapping
user reference -> wrong buffer
```

## Where the analogy ends

These are conceptual host examples. An array index stands for a generated pool and a pointer to a pointer stands for a stable virtual reference. The mapping records a backing object and a lifetime. A real driver uses the DMA API and its returned device address. The exercise performs no page migration, cache maintenance, DMA or inference.
