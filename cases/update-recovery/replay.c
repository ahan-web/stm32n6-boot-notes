/* Host simulation. Only struct store survives a restart. */
#include <stdbool.h>
#include <stdio.h>

struct pair {
    unsigned weights, preprocessing;
};

static const struct pair previous = {5, 5};
static const struct pair target = {6, 6};

enum phase { EMPTY, DOWNLOADED, WEIGHTS_ONLY, PAIRED, SELECTED, REJECTED };
enum fault {
    INCOMPATIBLE = 1, COPY_FAILED = 2, STALE_REPORT = 4,
    WRONG_PAIR = 8, SAVE_MISSED = 16
};

struct store {
    enum phase phase;
    struct pair offer, staged;
    unsigned recorded, faults;
};

static bool same(struct pair a, struct pair b)
{
    return a.weights == b.weights && a.preprocessing == b.preprocessing;
}

/* One offer per replay. A second delivery cannot restart or replace it. */
static bool deliver(struct store *s, struct pair offer)
{
    if (s->phase != EMPTY)
        return same(offer, s->offer);
    s->offer = offer;
    s->phase = DOWNLOADED;
    return true;
}

static void reject(struct store *s, enum fault reason)
{
    s->faults |= reason;
    s->phase = REJECTED;
}

/* One logical save per step. The destination verdict applies only at PAIRED. */
static void advance(struct store *s, bool destination_ok)
{
    switch (s->phase) {
    case DOWNLOADED:
        if (!same(s->offer, target)) {
            reject(s, INCOMPATIBLE);
            return;
        }
        s->staged.weights = s->offer.weights;
        s->phase = WEIGHTS_ONLY;
        break;
    case WEIGHTS_ONLY:
        s->staged.preprocessing = s->offer.preprocessing;
        s->phase = PAIRED;
        break;
    case PAIRED:
        if (destination_ok && same(s->staged, target))
            s->phase = SELECTED;
        else
            reject(s, COPY_FAILED);
        break;
    default:
        break;
    }
}

static struct pair next_boot(const struct store *s)
{
    return s->phase == SELECTED ? s->staged : previous;
}

struct report {
    unsigned session;
    struct pair running;
};

enum result { UNKNOWN, FALLBACK, UNCONFIRMED, RECORD_STALE, ACTIVE };

/* The caller supplies a new session and an independent observation per boot. */
static enum result observe(struct store *s, unsigned session,
                           struct report r, bool save_ok)
{
    if (r.session != session) {
        s->faults |= STALE_REPORT;
        return UNKNOWN;
    }
    if (!same(r.running, next_boot(s))) {
        reject(s, WRONG_PAIR);
        return UNCONFIRMED;
    }
    if (s->phase != SELECTED)
        return FALLBACK;
    if (s->recorded != r.running.weights) {
        if (!save_ok) {
            s->faults |= SAVE_MISSED;
            return RECORD_STALE;
        }
        s->recorded = r.running.weights;
    }
    return ACTIVE;
}

#ifndef REPLAY_TEST
int main(void)
{
    struct store s = {.recorded = 5};
    deliver(&s, target);
    advance(&s, true);
    struct pair p = next_boot(&s);
    printf("weights only -> next boot %u/%u\n", p.weights, p.preprocessing);
    advance(&s, true);

    struct store failed = s;
    failed.recorded = 6;
    advance(&failed, false);
    p = next_boot(&failed);
    printf("copy failed -> record %u, next boot %u/%u\n",
           failed.recorded, p.weights, p.preprocessing);

    advance(&s, true);
    struct store old = s;
    if (observe(&old, 1, (struct report){1, previous}, true) != UNCONFIRMED)
        return 1;
    p = next_boot(&old);
    printf("old pair reported -> unconfirmed, next boot %u/%u\n",
           p.weights, p.preprocessing);

    if (observe(&s, 2, (struct report){2, target}, false) != RECORD_STALE)
        return 1;
    printf("new pair reported -> record stale (%u)\n", s.recorded);
    if (observe(&s, 3, (struct report){3, target}, true) != ACTIVE)
        return 1;
    printf("new pair reported again -> active, record %u, save failure retained: %s\n",
           s.recorded, (s.faults & SAVE_MISSED) ? "yes" : "no");
    return 0;
}
#endif
