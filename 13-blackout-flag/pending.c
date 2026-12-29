#include <stdbool.h>
#include <stdio.h>

struct inbox {
    unsigned items[2], head, used;
    bool pending;
};

static bool enqueue(struct inbox *q, unsigned value)
{
    if (q->used == 2)
        return false;
    q->items[(q->head + q->used) % 2] = value;
    q->used++;
    return true;
}

static bool read_sample(struct inbox *q, unsigned *value)
{
    if (!q->used)
        return false;
    *value = q->items[q->head];
    q->head = (q->head + 1) % 2;
    q->used--;
    return true;
}

static bool take_notice(struct inbox *q)
{
    bool seen = q->pending;
    q->pending = false;
    return seen;
}

static int check(const char *label, bool matches)
{
    printf("%s -> %s\n", label, matches ? "pass" : "fail");
    return !matches;
}

int main(void)
{
    struct inbox q = {0};
    unsigned value = 0;
    int errors = check("fill", enqueue(&q, 8) && enqueue(&q, 3));
    errors += check("reject overflow", !enqueue(&q, 5));
    for (int edge = 0; edge < 3; ++edge)
        q.pending = true;
    errors += check("one notice", take_notice(&q) && !take_notice(&q));
    errors += check("oldest", read_sample(&q, &value) && value == 8);
    errors += check("reuse slot", enqueue(&q, 6));
    q.pending = true;
    errors += check("another notice", take_notice(&q));
    errors += check("second", read_sample(&q, &value) && value == 3);
    errors += check("newest", read_sample(&q, &value) && value == 6);
    errors += check("empty", !read_sample(&q, &value));
    return errors != 0;
}
