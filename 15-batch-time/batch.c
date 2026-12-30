#include <stdbool.h>
#include <stdio.h>

struct anchor {
    bool synced;
    unsigned tick, utc_ms;
};

struct transaction {
    unsigned id, pending;
};

static bool stamp(struct anchor clock, unsigned tick, unsigned *utc)
{
    if (!clock.synced || tick < clock.tick)
        return false;
    *utc = clock.utc_ms + (tick - clock.tick);
    return true;
}

static bool acknowledge(struct transaction *tx, unsigned id, unsigned count)
{
    if (!tx->pending || tx->id != id || tx->pending != count)
        return false;
    tx->pending = 0;
    return true;
}

static int check(const char *label, bool ok)
{
    printf("%s -> %s\n", label, ok ? "pass" : "fail");
    return !ok;
}

int main(void)
{
    struct anchor clock = {false, 80, 900};
    unsigned first = 0, second = 0;
    int errors = check("hold before sync", !stamp(clock, 82, &first));
    clock.synced = true;
    errors += check("old tick", !stamp(clock, 79, &first));
    errors += check("two capture times", stamp(clock, 82, &first) &&
                    stamp(clock, 89, &second) && first == 902 && second == 909);
    struct transaction tx = {7, 2};
    unsigned stored = tx.pending;
    /* The first reply is lost. A naive receiver appends the retry. */
    stored += tx.pending;
    errors += check("duplicate rows", stored == 4 && tx.pending == 2);
    errors += check("wrong batch", !acknowledge(&tx, 6, 2) && tx.pending == 2);
    errors += check("partial receipt", !acknowledge(&tx, 7, 1) && tx.pending == 2);
    /* A receiver may report zero rows after a failed write. */
    errors += check("empty receipt", !acknowledge(&tx, 7, 0) && tx.pending == 2);
    errors += check("matched receipt", acknowledge(&tx, 7, 2) && tx.pending == 0);
    errors += check("repeated receipt", !acknowledge(&tx, 7, 2));
    return errors != 0;
}
