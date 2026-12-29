#include <stdbool.h>
#include <stdio.h>

struct node {
    unsigned id, accepted, last;
};

struct reply {
    unsigned sender, operation, words, value;
    bool intact;
};

static bool poll_node(struct node *target, const struct reply *r)
{
    if (!r || !r->intact || r->sender != target->id ||
        r->operation != 4 || r->words != 1)
        return false;
    target->accepted++;
    target->last = r->value;
    return true;
}

int main(void)
{
    struct node bus[] = {{17, 0, 0}, {29, 0, 0}};
    const struct {
        const char *label;
        unsigned slot;
        struct reply frame;
        bool accept;
        unsigned a_count, a_last, b_count, b_last;
    } steps[] = {
        {"silence", 0, {0}, false, 0, 0, 0, 0},
        {"discover B", 1, {29, 4, 1, 9, true}, true, 0, 0, 1, 9},
        {"late B for A", 0, {29, 4, 1, 8, true}, false, 0, 0, 1, 9},
        {"bad check", 0, {17, 4, 1, 6, false}, false, 0, 0, 1, 9},
        {"discover A", 0, {17, 4, 1, 0, true}, true, 1, 0, 1, 9},
        {"wrong request", 1, {29, 3, 1, 2, true}, false, 1, 0, 1, 9},
        {"short frame", 0, {17, 4, 0, 7, true}, false, 1, 0, 1, 9},
        {"poll B", 1, {29, 4, 1, 3, true}, true, 1, 0, 2, 3}
    };
    int errors = 0;
    for (size_t i = 0; i < sizeof steps / sizeof steps[0]; ++i) {
        const struct reply *r = &steps[i].frame;
        bool ok = poll_node(&bus[steps[i].slot], r->sender ? r : NULL);
        printf("%s -> %s\n", steps[i].label, ok ? "accepted" : "ignored");
        errors += ok != steps[i].accept ||
                  bus[0].accepted != steps[i].a_count || bus[0].last != steps[i].a_last ||
                  bus[1].accepted != steps[i].b_count || bus[1].last != steps[i].b_last;
    }
    return errors != 0;
}
