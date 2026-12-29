#include <stdbool.h>
#include <stdio.h>

enum clock_path {
    ENGINE = 1, WORK_RAM = 2, CACHE = 4, CACHE_RAM = 8, BUS = 16, XSPI = 32,
    ALL = ENGINE | WORK_RAM | CACHE | CACHE_RAM | BUS | XSPI
};

enum result {
    SETUP, COMPUTE, MEMORY, NO_IRQ, NO_WAKE, NO_HANDLER, NO_POST, RESUMED
};

struct job {
    bool entered_sleep;
    unsigned gated_in_sleep;
    bool cache_ready, irq_enabled, wake_enabled, routed, post;
};

static enum result run(struct job j)
{
    /* One ThreadX caller waits on an empty completion semaphore.
       Core state is a separate input to the experiment. */
    unsigned semaphore = 0;
    unsigned clocks = ALL;
    if (j.entered_sleep)
        clocks &= ~j.gated_in_sleep;

    if (!j.cache_ready) return SETUP;
    const unsigned compute = ENGINE | WORK_RAM;
    if ((clocks & compute) != compute) return COMPUTE;

    /* This job always misses in the accelerator cache. */
    const unsigned read = CACHE | CACHE_RAM | BUS | XSPI;
    if ((clocks & read) != read) return MEMORY;

    /* Hardware has finished. Follow its notification to the waiter. */
    if (!j.irq_enabled) return NO_IRQ;
    if (j.entered_sleep && !j.wake_enabled) return NO_WAKE;
    if (!j.routed) return NO_HANDLER;
    if (j.post) ++semaphore;
    return semaphore ? RESUMED : NO_POST;
}

static int check(const char *label, struct job j, enum result expected)
{
    static const char *const names[] = {
        "cache setup missing", "compute blocked", "read blocked",
        "done without IRQ", "IRQ pending, asleep", "no handler",
        "handler ran, waiter blocked", "waiter resumed"
    };
    enum result actual = run(j);
    printf("%s -> %s\n", label, names[actual]);
    return actual != expected;
}

int main(void)
{
    struct job awake = {false, XSPI, true, true, true, true, true};
    int errors = check("blocked thread, awake core", awake, RESUMED);
    struct job test = awake;
    test.cache_ready = false;
    errors += check("missing initialization", test, SETUP);

    test = awake;
    test.entered_sleep = true;
    errors += check("Sleep gates XSPI", test, MEMORY);
    test.gated_in_sleep = WORK_RAM;
    errors += check("Sleep gates working RAM", test, COMPUTE);
    test.gated_in_sleep = CACHE_RAM;
    errors += check("Sleep gates cache RAM", test, MEMORY);

    test.gated_in_sleep = 0;
    errors += check("Sleep retains paths", test, RESUMED);
    test.wake_enabled = false;
    errors += check("wake disabled", test, NO_WAKE);

    test = awake;
    test.irq_enabled = false;
    errors += check("source disabled", test, NO_IRQ);
    test = awake;
    test.routed = false;
    errors += check("delivery blocked", test, NO_HANDLER);
    test = awake;
    test.post = false;
    errors += check("missing post", test, NO_POST);
    return errors != 0;
}
