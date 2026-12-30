# Tracing Wi-Fi HaLow from DHCP to the UART ring

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

A TCP connection and a correctly delivered binary frame need different evidence. This STM32N6 example moves a known sample through a wrapping software ring.

## Reading order

1. Read [the decision record](ADR.md) to distinguish a historical receive design from the selected path.
2. Run [receive.c](receive.c). Start with the newline case, then compare the two counters in `inspect`.

## Build and run

From the repository root, use a POSIX shell with GCC and mktemp. The program runs in a temporary directory.

```sh
cd 05-halow-receive
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror receive.c -o "$out/receive" &&
"$out/receive"
```

Expected output with exit status zero follows. Any unexpected result prints an exclamation mark and makes the program exit with status one.

```text
bridge investigation -> NO LEASE
lease alone -> NO SOCKET
wrap with newline -> FRAME OK
two counts -> EXTRA ADVANCE
early end -> SHORT FRAME
same size -> WRONG BYTE
```

Only the index wraps. The logical cursor must advance once per input byte. Changing the final character preserves the count but fails the content check.

## Where the analogy ends

Lease and connection are supplied facts. The samples are short, null-terminated host strings with no embedded zero. The expected payload is compared by length. The extra advance is a synthetic fault. No actual modem traffic, concurrency, timing, overflow handling, range or throughput is tested.
