#include <stdbool.h>
#include <stdio.h>

struct offer {
    unsigned format, graph, weights_group, params_group;
    bool header_ok, payload_ok, destination_ok;
    unsigned recorded, observed;
};

enum result { FORMAT, DAMAGE, MISMATCH, WRITE, UNCONFIRMED, STALE_RECORD, ACTIVE };

static enum result inspect(struct offer o)
{
    if (o.format != 2)
        return FORMAT;
    if (!o.header_ok || !o.payload_ok)
        return DAMAGE;
    if (o.graph != 8 || o.weights_group != o.params_group)
        return MISMATCH;
    if (!o.destination_ok)
        return WRITE;
    if (o.observed != o.weights_group)
        return UNCONFIRMED;
    return o.recorded == o.observed ? ACTIVE : STALE_RECORD;
}

static int check(const char *label, struct offer o, enum result expected)
{
    const char *names[] = {"unknown format", "damaged", "incompatible",
                           "apply failed", "unconfirmed", "record stale", "active"};
    enum result got = inspect(o);
    printf("%s -> %s\n", label, names[got]);
    return got != expected;
}

int main(void)
{
    struct offer good = {2, 8, 6, 6, true, true, true, 6, 6};
    int errors = check("matched pair", good, ACTIVE);
    struct offer t = good;
    t.format++;
    errors += check("new layout", t, FORMAT);
    t = good;
    t.header_ok = false;
    errors += check("changed metadata", t, DAMAGE);
    t = good;
    t.payload_ok = false;
    errors += check("short payload", t, DAMAGE);
    t = good;
    t.graph++;
    errors += check("different graph", t, MISMATCH);
    t = good;
    t.params_group--;
    errors += check("old preprocessing", t, MISMATCH);
    t = good;
    t.destination_ok = false;
    errors += check("record ahead of copy", t, WRITE);
    t = good;
    t.observed--;
    errors += check("old pair reported", t, UNCONFIRMED);
    t = good;
    t.recorded--;
    errors += check("save missed", t, STALE_RECORD);
    return errors != 0;
}
