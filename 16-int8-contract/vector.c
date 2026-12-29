#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>

struct layout {
    unsigned steps, features;
    bool signed_input;
};

/* Synthetic features use different centers and a step of two.
   C integer division rounds toward zero in this exercise. */
static bool encode(struct layout l, const int16_t raw[4], int8_t out[4])
{
    if (l.steps != 2 || l.features != 2 || !l.signed_input)
        return false;
    const int center[] = {4, 10};
    for (unsigned i = 0; i < 4; ++i) {
        int value = ((int)raw[i] - center[i % 2]) / 2;
        if (value < -128) value = -128;
        if (value > 127) value = 127;
        out[i] = (int8_t)value;
    }
    return true;
}

static bool matches(struct layout l, const int16_t raw[4], const int8_t ref[4])
{
    int8_t out[4];
    if (!encode(l, raw, out))
        return false;
    for (unsigned i = 0; i < 4; ++i)
        if (out[i] != ref[i]) return false;
    return true;
}

int main(void)
{
    const int8_t expected[] = {0, -2, 3, 1};
    const int16_t input[] = {4, 5, 11, 12};
    const int16_t swapped[] = {5, 4, 12, 11};
    const int16_t extremes[] = {-400, 400, 3, 11};
    const int8_t limits[] = {-128, 127, 0, 0};
    const struct layout good = {2, 2, true};
    const struct {
        const char *label;
        struct layout spec;
        const int16_t *raw;
        const int8_t *ref;
        bool expected_match;
    } tests[] = {
        {"reference", good, input, expected, true},
        {"limits", good, extremes, limits, true},
        {"same length", {1, 4, true}, input, expected, false},
        {"unsigned", {2, 2, false}, input, expected, false},
        {"swapped features", good, swapped, expected, false},
        {"wrong reference", good, input, limits, false}
    };
    int errors = 0;
    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
        bool match = matches(tests[i].spec, tests[i].raw, tests[i].ref);
        printf("%s -> %s\n", tests[i].label, match ? "match" : "reject");
        errors += match != tests[i].expected_match;
    }
    return errors != 0;
}
