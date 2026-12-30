# What happened while the inference thread waited?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

Follow one blocked caller through a synthetic cache miss, completion interrupt and semaphore post.

## Reading order

1. Read [the decision record](ADR.md) for the constraints and alternatives.
2. Open [completion.c](completion.c). Compare the awake case and the XSPI case. Only core state changes. Then find the cases where the accelerator has finished but the caller still waits.

## Build and run

Run from the repository root in a POSIX shell with GCC and mktemp.

```sh
cd 19-npu-clocks || exit 1
out=$(mktemp -d) || exit 1
gcc -std=c11 -Wall -Wextra -Werror completion.c -o "$out/completion" &&
"$out/completion"
```

Expect the following output and exit status zero. A failed expectation returns one.

```text
blocked thread, awake core -> waiter resumed
missing initialization -> cache setup missing
Sleep gates XSPI -> read blocked
Sleep gates working RAM -> compute blocked
Sleep gates cache RAM -> read blocked
Sleep retains paths -> waiter resumed
wake disabled -> IRQ pending, asleep
source disabled -> done without IRQ
delivery blocked -> no handler
missing post -> handler ran, waiter blocked
```

## Where the analogy ends

The clock mask is a set of invented dependencies. Sleep entry is supplied independently of the wait. Each result names the first unmet condition in one simplified sequence, with a successful post assumed to let the thread run. The model neither executes WFE nor implements ThreadX. Injected gates test a hypothesis. They establish no historical cause, timing or power figure.
