#include <stdbool.h>
#include <stdio.h>

enum view { QUIET, RULE_ONLY, MODEL_ONLY, BOTH };

struct history {
    unsigned samples, window[3];
    bool available, vote;
};

static enum view append(struct history *h, unsigned sample, bool inference_ok)
{
    h->window[h->samples % 3] = sample;
    ++h->samples;
    if (h->samples >= 3 && (h->samples - 3) % 2 == 0 && inference_ok) {
        /* A toy stand-in for a successful binary classifier. */
        h->vote = h->window[0] + h->window[1] + h->window[2] >= 6;
        h->available = true;
    }
    bool rule = sample == 4;
    if (h->available && h->vote)
        return rule ? BOTH : MODEL_ONLY;
    return rule ? RULE_ONLY : QUIET;
}

int main(void)
{
    struct history sensors[2] = {0};
    const struct {
        unsigned source, sample;
        bool success, available;
        enum view expected;
    } stream[] = {
        {0, 4, true, false, RULE_ONLY},
        {1, 0, true, false, QUIET},
        {0, 2, true, false, QUIET},
        {0, 1, true, true, MODEL_ONLY},
        {1, 0, true, false, QUIET},
        {0, 4, true, true, BOTH},
        {1, 4, false, false, RULE_ONLY},
        {0, 0, false, true, MODEL_ONLY},
        {0, 0, true, true, MODEL_ONLY},
        {1, 0, true, false, QUIET},
        {0, 0, true, true, QUIET},
        {1, 1, true, true, QUIET}
    };
    const char *names[] = {"quiet", "rule", "model", "both"};
    int errors = 0;
    for (size_t i = 0; i < sizeof stream / sizeof stream[0]; ++i) {
        struct history *h = &sensors[stream[i].source];
        enum view got = append(h, stream[i].sample, stream[i].success);
        printf("%c%u -> %s (%s)\n", 'A' + stream[i].source, h->samples,
               names[got], h->available ? "vote available" : "waiting");
        errors += got != stream[i].expected || h->available != stream[i].available;
    }
    return errors != 0;
}
