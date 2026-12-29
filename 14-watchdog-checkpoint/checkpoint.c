#include <stdbool.h>
#include <stdio.h>

enum phase { ABSENT, STARTED, SAMPLED, SENT };
enum report { OTHER_RESET, NO_RECORD, LAST_START, LAST_SAMPLE, LAST_SEND };

struct record {
    unsigned session;
    enum phase last;
    bool intact;
};

static enum report recover(unsigned previous, bool watchdog, struct record r)
{
    if (!watchdog)
        return OTHER_RESET;
    if (!r.intact || r.session != previous || r.last == ABSENT)
        return NO_RECORD;
    switch (r.last) {
    case STARTED: return LAST_START;
    case SAMPLED: return LAST_SAMPLE;
    case SENT: return LAST_SEND;
    default: return NO_RECORD;
    }
}

int main(void)
{
    const struct {
        const char *label;
        bool watchdog;
        struct record saved;
        enum report expected;
    } cases[] = {
        {"manual restart", false, {6, SENT, true}, OTHER_RESET},
        {"lost record", true, {6, ABSENT, false}, NO_RECORD},
        {"torn write", true, {6, SAMPLED, false}, NO_RECORD},
        {"older run", true, {5, SENT, true}, NO_RECORD},
        {"only startup", true, {6, STARTED, true}, LAST_START},
        {"sample recorded", true, {6, SAMPLED, true}, LAST_SAMPLE},
        {"send recorded", true, {6, SENT, true}, LAST_SEND}
    };
    const char *names[] = {"other reset", "no usable record", "last start",
                           "last sample", "last send"};
    int errors = 0;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        enum report got = recover(6, cases[i].watchdog, cases[i].saved);
        printf("%s -> %s\n", cases[i].label, names[got]);
        errors += got != cases[i].expected;
    }
    /* Only supervisor progress is required by this policy. */
    const unsigned supervisor = 1, worker = 2;
    const unsigned required = supervisor;
    bool supervisor_alone = (supervisor & required) == required;
    bool worker_alone = (worker & required) == required;
    printf("supervisor alone -> %s\n", supervisor_alone ? "eligible" : "blocked");
    printf("worker alone -> %s\n", worker_alone ? "eligible" : "blocked");
    errors += !supervisor_alone || worker_alone;
    return errors != 0;
}
