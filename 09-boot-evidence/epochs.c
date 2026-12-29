#include <stdbool.h>
#include <stdio.h>

enum path { UNKNOWN, ROM_DFU, ENTERED, EARLY_FAULT, CONTRADICTION };

struct evidence {
    unsigned attempt, fault_attempt;
    bool rom_identified, app_marker;
};

static enum path classify(struct evidence e)
{
    bool fresh = e.fault_attempt == e.attempt;
    if (e.rom_identified)
        return e.app_marker || fresh ? CONTRADICTION : ROM_DFU;
    if (fresh)
        return EARLY_FAULT;
    return e.app_marker ? ENTERED : UNKNOWN;
}

int main(void)
{
    const struct {
        const char *label;
        struct evidence observation;
        enum path expected;
    } trials[] = {
        {"silent port", {4, 0, false, false}, UNKNOWN},
        {"application marker", {4, 0, false, true}, ENTERED},
        {"fault before marker", {4, 4, false, false}, EARLY_FAULT},
        {"next reset", {5, 4, true, false}, ROM_DFU},
        {"stale breadcrumb", {6, 4, false, false}, UNKNOWN},
        {"mixed captures", {7, 7, true, false}, CONTRADICTION},
        {"two entries", {8, 0, true, true}, CONTRADICTION}
    };
    const char *paths[] = {"unknown", "ROM DFU", "app entered",
                           "early app fault", "conflict"};
    int errors = 0;
    for (size_t i = 0; i < sizeof trials / sizeof trials[0]; ++i) {
        enum path got = classify(trials[i].observation);
        printf("%s -> %s\n", trials[i].label, paths[got]);
        errors += got != trials[i].expected;
    }
    return errors != 0;
}
