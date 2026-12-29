#include <stdbool.h>
#include <stdio.h>

struct handoff {
    bool ssbl_loaded, app_loaded;
    bool stack_allowed, entry_tagged;
    bool sources_quiet, context_selected;
    bool app_seen;
};

enum result { FIRST_LOAD, SECOND_LOAD, VECTOR, ACTIVE, CONTEXT, UNCONFIRMED, SEEN };
static const char *const labels[] = {
    "SSBL LOAD FAILED", "APP LOAD FAILED", "INVALID VECTOR", "BUSY SOURCE",
    "WRONG CONTEXT", "ENTRY UNKNOWN", "APP OBSERVED"
};

static enum result assess(struct handoff h)
{
    if (!h.ssbl_loaded)
        return FIRST_LOAD;
    if (!h.app_loaded)
        return SECOND_LOAD;
    if (!h.stack_allowed || !h.entry_tagged)
        return VECTOR;
    if (!h.sources_quiet)
        return ACTIVE;
    if (!h.context_selected)
        return CONTEXT;
    return h.app_seen ? SEEN : UNCONFIRMED;
}

static int probe(const char *name, enum result actual, enum result expected)
{
    int match = actual == expected;
    printf("%s -> %s%s\n", name, labels[actual], match ? "" : " !");
    return !match;
}

int main(void)
{
    const struct handoff ready = { true, true, true, true, true, true, true };
    int errors = probe("App witness", assess(ready), SEEN);
    struct handoff h = ready;
    h.ssbl_loaded = false;
    errors += probe("FSBL copy", assess(h), FIRST_LOAD);
    h = ready;
    h.app_loaded = false;
    errors += probe("SSBL copy", assess(h), SECOND_LOAD);
    h = ready;
    h.stack_allowed = false;
    errors += probe("stack outside policy", assess(h), VECTOR);
    h = ready;
    h.entry_tagged = false;
    errors += probe("missing entry bit", assess(h), VECTOR);
    h = ready;
    h.sources_quiet = false;
    errors += probe("loader tick active", assess(h), ACTIVE);
    h = ready;
    h.context_selected = false;
    errors += probe("old vector table", assess(h), CONTEXT);
    h = ready;
    h.app_seen = false;
    errors += probe("loader evidence alone", assess(h), UNCONFIRMED);
    return errors != 0;
}
