#include <stdbool.h>
#include <stdio.h>

enum bank { AXISRAM1, AXISRAM5 };
enum master { CPU, NPU };
enum verdict { CLEAR, SHARED_BANK, NO_ROUTE, COLLISION };

struct span {
    int begin, end;  /* End excluded. */
};

struct use {
    enum bank bank;
    struct span slots, lifetime;
};

static bool overlap(struct span a, struct span b)
{
    return a.begin < b.end && b.begin < a.end;
}

static bool reachable(enum master who, enum bank bank, bool bridge)
{
    if (who == CPU && bank == AXISRAM1) return true;
    if (who == NPU && bank == AXISRAM5) return true;
    return bridge;
}

static enum verdict inspect(struct use input, struct use next, bool bridge)
{
    /* The linker reserves the running image. The network compiler
       supplies the entire input allocation, including its padding. */
    const struct use image = {AXISRAM1, {0, 4}, {0, 8}};
    if (!reachable(CPU, image.bank, bridge) ||
        !reachable(CPU, next.bank, bridge) ||
        !reachable(CPU, input.bank, bridge) ||
        !reachable(NPU, input.bank, bridge))
        return NO_ROUTE;

    const struct use plan[] = {image, input, next};
    enum verdict result = CLEAR;
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < i; ++j) {
            struct use a = plan[i], b = plan[j];
            if (a.bank != b.bank || !overlap(a.lifetime, b.lifetime))
                continue;
            if (overlap(a.slots, b.slots)) return COLLISION;
            result = SHARED_BANK;
        }
    }
    return result;
}

int main(void)
{
    const struct use generated = {AXISRAM5, {0, 4}, {1, 5}};
    const struct use staging = {AXISRAM1, {4, 7}, {2, 6}};
    const struct {
        const char *label;
        struct use next;
        bool bridge;
        enum verdict expected;
    } tests[] = {
        {"separate staging", staging, true, SHARED_BANK},
        {"CPU path closed", staging, false, NO_ROUTE},
        {"image overlap", {AXISRAM1, {3, 6}, {2, 4}}, true, COLLISION},
        {"input padding", {AXISRAM5, {3, 6}, {2, 4}}, true, COLLISION},
        {"adjacent slots", {AXISRAM5, {4, 7}, {2, 4}}, true, SHARED_BANK},
        {"early reuse", {AXISRAM5, {0, 4}, {4, 7}}, true, COLLISION},
        {"after release", {AXISRAM5, {0, 4}, {5, 7}}, true, CLEAR}
    };
    const char *const names[] = {
        "clear", "shared bank", "unreachable", "collision"
    };
    int errors = 0;
    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
        enum verdict result = inspect(generated, tests[i].next, tests[i].bridge);
        printf("%s -> %s\n", tests[i].label, names[result]);
        errors += result != tests[i].expected;
    }
    return errors != 0;
}
