#define REPLAY_TEST
#include "../replay.c"
#include <assert.h>

#ifdef NDEBUG
#error These tests require assertions
#endif

static void unchanged(struct store a, struct store b)
{
    assert(a.phase == b.phase && a.recorded == b.recorded);
    assert(a.faults == b.faults);
    assert(same(a.offer, b.offer) && same(a.staged, b.staged));
}

/* Discard the caller's session. Reconstruct the choice twice from storage. */
static struct store restart(struct store saved, struct pair offer,
                            struct pair expected, unsigned session)
{
    struct store s = saved;
    for (unsigned i = 0; i < 2; ++i) {
        assert(same(next_boot(&s), expected));
        if (s.phase != EMPTY) {
            assert(deliver(&s, offer));
            assert(!deliver(&s, (struct pair){9, 9}));
        }
        unchanged(s, saved);
    }
    /* Probe a separate copy so these reports cannot advance the main path. */
    struct store probe = saved;
    assert(observe(&probe, session, (struct report){session - 1, expected}, true) == UNKNOWN);
    saved.faults |= STALE_REPORT;
    unchanged(probe, saved);
    enum result want = expected.weights == 6 ? ACTIVE : FALLBACK;
    assert(observe(&probe, session + 1, (struct report){session + 1, expected}, true) == want);
    if (want == ACTIVE)
        saved.recorded = 6;
    unchanged(probe, saved);
    return s;
}

enum event { DOWNLOAD, WEIGHTS, PARAMS, VERIFY, BAD_COPY, REFUSE,
             STALE, OLD, MIXED, MISS, CONFIRM };

static void step(struct store *s, enum event e, struct pair offer, unsigned session)
{
    struct report r = {session, {6, 6}};
    switch (e) {
    case DOWNLOAD:
        assert(deliver(s, offer));
        assert(s->phase == DOWNLOADED);
        struct store first = *s;
        assert(deliver(s, offer));
        unchanged(*s, first);
        break;
    case WEIGHTS:
        advance(s, true);
        assert(s->phase == WEIGHTS_ONLY && same(s->staged, (struct pair){6, 0}));
        break;
    case PARAMS:
        advance(s, true);
        assert(s->phase == PAIRED && same(s->staged, (struct pair){6, 6}));
        break;
    case VERIFY:
        advance(s, true);
        assert(s->phase == SELECTED);
        break;
    case BAD_COPY:
    case REFUSE:
        advance(s, e != BAD_COPY);
        assert(s->phase == REJECTED);
        if (e == REFUSE)
            assert(same(s->staged, (struct pair){0, 0}));
        break;
    case STALE:
        r.session--;
        assert(observe(s, session, r, true) == UNKNOWN);
        assert(s->faults & STALE_REPORT);
        assert(s->recorded == 5);
        break;
    case OLD:
    case MIXED:
        r.running = e == OLD ? (struct pair){5, 5} : (struct pair){6, 5};
        assert(observe(s, session, r, true) == UNCONFIRMED);
        assert(s->phase == REJECTED);
        break;
    case MISS:
        assert(observe(s, session, r, false) == RECORD_STALE);
        assert(s->faults & SAVE_MISSED);
        assert(s->recorded == 5);
        break;
    case CONFIRM:
        assert(observe(s, session, r, true) == ACTIVE);
        assert(s->recorded == 6);
        break;
    }
}

struct path {
    const char *name;
    struct pair offer;
    unsigned initial_record, final_record, faults;
    enum event events[7];
    unsigned count;
};

static struct store run(const struct path *p, unsigned cut)
{
    struct store s = {.recorded = p->initial_record};
    struct pair expected = {5, 5};
    unsigned session = 1;
    for (unsigned i = 0; i <= p->count; ++i) {
        assert(same(next_boot(&s), expected));
        if (i == cut) {
            s = restart(s, p->offer, expected, session);
            session += 2;
        }
        if (i == p->count)
            break;
        enum event e = p->events[i];
        step(&s, e, p->offer, session++);
        if (e == VERIFY)
            expected = (struct pair){6, 6};
        if (e == OLD || e == MIXED)
            expected = (struct pair){5, 5};
    }
    assert(s.faults == p->faults && s.recorded == p->final_record);
    struct store final = s;
    for (unsigned i = 0; i < 2; ++i) {
        advance(&s, true);
        struct report fresh = {session, expected};
        enum result want = expected.weights == 6 ? ACTIVE : FALLBACK;
        assert(observe(&s, session, fresh, true) == want);
        unchanged(s, final);
        ++session;
    }
    return s;
}

static void check_evidence(void)
{
    struct store s = {.recorded = 6};
    assert(deliver(&s, target));
    advance(&s, true);
    advance(&s, true);
    s.staged.preprocessing = 5;
    advance(&s, true);
    assert(s.phase == REJECTED && s.faults == COPY_FAILED);
    assert(same(next_boot(&s), previous));

    s = (struct store){.recorded = 6};
    assert(deliver(&s, target));
    assert(observe(&s, 1, (struct report){1, target}, true) == UNCONFIRMED);
    assert(same(next_boot(&s), previous) && s.faults == WRONG_PAIR);

    s = (struct store){.recorded = 5};
    assert(deliver(&s, target));
    for (int i = 0; i < 3; ++i)
        advance(&s, true);
    assert(observe(&s, 1, (struct report){1, target}, true) == ACTIVE);
    assert(observe(&s, 2, (struct report){1, target}, true) == UNKNOWN);
    assert(observe(&s, 3, (struct report){3, previous}, true) == UNCONFIRMED);
    assert(s.recorded == 6 && same(next_boot(&s), previous));
    assert(s.faults == (STALE_REPORT | WRONG_PAIR));
}

int main(void)
{
    const struct path paths[] = {
        {"clean", {6, 6}, 5, 6, 0,
         {DOWNLOAD, WEIGHTS, PARAMS, VERIFY, CONFIRM}, 5},
        {"old preprocessing", {6, 5}, 5, 5, INCOMPATIBLE, {DOWNLOAD, REFUSE}, 2},
        {"old weights", {5, 6}, 5, 5, INCOMPATIBLE, {DOWNLOAD, REFUSE}, 2},
        {"unknown pair", {0, 0}, 5, 5, INCOMPATIBLE, {DOWNLOAD, REFUSE}, 2},
        {"record ahead", {6, 6}, 6, 6, COPY_FAILED,
         {DOWNLOAD, WEIGHTS, PARAMS, BAD_COPY}, 4},
        {"old pair reported", {6, 6}, 5, 5, WRONG_PAIR,
         {DOWNLOAD, WEIGHTS, PARAMS, VERIFY, OLD}, 5},
        {"mixed report", {6, 6}, 5, 5, WRONG_PAIR,
         {DOWNLOAD, WEIGHTS, PARAMS, VERIFY, MIXED}, 5},
        {"repair", {6, 6}, 5, 6, STALE_REPORT | SAVE_MISSED,
         {DOWNLOAD, WEIGHTS, PARAMS, VERIFY, STALE, MISS, CONFIRM}, 7}
    };
    unsigned cuts = 0;
    size_t count = sizeof paths / sizeof paths[0];
    for (size_t i = 0; i < count; ++i) {
        const struct path *p = &paths[i];
        struct store reference = run(p, p->count + 1);
        for (unsigned cut = 0; cut <= p->count; ++cut) {
            unchanged(run(p, cut), reference);
            ++cuts;
        }
        printf("%s -> %u cuts passed\n", p->name, p->count + 1);
    }
    check_evidence();
    printf("%zu paths, %u cuts, evidence checks passed\n", count, cuts);
    return 0;
}
