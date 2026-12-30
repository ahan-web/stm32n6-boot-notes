# Can the next instruction survive a settings save?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Follow a single NOR from an indirect save through a mapped inference and back to the writer. On my own dev kit, I confirmed that the later build copied weights from NOR to PSRAM on a separate XSPI interface.

## Reading order

1. Read [the decision record](ADR.md) for the constraints and alternatives.
2. Open [save.c](save.c). Compare the three live dependencies with the later case where every reader has finished. Watch the controller mode and the driver's flag separately.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 17-xip-load-and-run || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror save.c -o "$out/save" &&
"$out/save"
```

Expect the following output and exit status zero. A failed expectation returns one.

```text
XIP writer -> instruction fetch
RAM writer, NOR handler -> interrupt
RAM writer, live weights -> data reader
before inference -> verified
stale ready flag -> wrong mode
teardown only -> wrong mode
flag cleared only -> wrong mode
fresh indirect setup -> verified
bad restart read -> readback mismatch
```

## Where the analogy ends

The first three checks predict unsafe access before changing mode. The remaining cases simulate a driver and a fresh reader using one synthetic integer. The model assumes a successful teardown when requested and omits command timing, record validation, power loss and the next inference. It performs no hardware reset.
