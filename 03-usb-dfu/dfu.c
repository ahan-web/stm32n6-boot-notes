#include <stdbool.h>
#include <stdio.h>

enum target { LOADER, APPLICATION };
enum result { PROVISION, NORMAL_BOOT, RECEIVE_FAILED, NO_REQUEST, WAITING, COPY_FAILED, COPIED };
static const char *const labels[] = {
    "SEPARATE PROGRAMMER", "ORDINARY BOOT", "TRANSFER ERROR",
    "NO PENDING RECORD", "AWAITING APPLY", "APPLY ERROR", "APPLIED"
};

struct attempt {
    enum target target;
    bool selected, write_ok, pending, next_boot, copy_ok;
};

static enum result classify(struct attempt a)
{
    if (a.target == LOADER)
        return PROVISION;
    if (!a.selected)
        return NORMAL_BOOT;
    if (!a.write_ok)
        return RECEIVE_FAILED;
    if (!a.pending)
        return NO_REQUEST;
    if (!a.next_boot)
        return WAITING;
    return a.copy_ok ? COPIED : COPY_FAILED;
}

static int probe(const char *name, enum result actual, enum result expected)
{
    int match = actual == expected;
    printf("%s -> %s%s\n", name, labels[actual], match ? "" : " !");
    return !match;
}

int main(void)
{
    struct attempt a = { .target = LOADER };
    int errors = probe("install receiver", classify(a), PROVISION);
    a.target = APPLICATION;
    errors += probe("button skipped", classify(a), NORMAL_BOOT);
    a.selected = true;
    errors += probe("erase rejected", classify(a), RECEIVE_FAILED);
    a.write_ok = true;
    errors += probe("write alone", classify(a), NO_REQUEST);
    a.pending = true;
    errors += probe("manifestation", classify(a), WAITING);
    a.next_boot = true;
    errors += probe("destination failure", classify(a), COPY_FAILED);
    a.copy_ok = true;
    errors += probe("successful copy", classify(a), COPIED);
    return errors != 0;
}
