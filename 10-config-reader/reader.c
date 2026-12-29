#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>

struct settings {
    unsigned rows, columns;
};

enum reason { LOADED, SHAPE, VERSION, CHECKSUM, RANGE };

static enum reason load(const uint8_t *p, size_t n, struct settings *out)
{
    *out = (struct settings){3, 4};
    if (n != 5 || p[0] != 'G')
        return SHAPE;
    if (p[1] != 2)
        return VERSION;
    if ((uint8_t)(p[0] + p[1] + p[2] + p[3]) != p[4])
        return CHECKSUM;
    if (!p[2] || !p[3] || p[2] * p[3] > 48)
        return RANGE;
    *out = (struct settings){p[2], p[3]};
    return LOADED;
}

static int test(const char *label, uint8_t *bytes, size_t n,
                enum reason expected, unsigned rows, unsigned columns)
{
    struct settings got = {99, 99};
    enum reason result = load(bytes, n, &got);
    const char *names[] = {"loaded", "shape", "version", "checksum", "range"};
    printf("%s -> %s, %u x %u\n", label, names[result], got.rows, got.columns);
    return result != expected || rows != got.rows || columns != got.columns;
}

int main(void)
{
    uint8_t data[] = {'G', 2, 6, 7, 'G' + 15};
    int errors = test("saved grid", data, 5, LOADED, 6, 7);
    errors += test("cut short", data, 3, SHAPE, 3, 4);
    data[0] = 'F';
    errors += test("other family", data, 5, SHAPE, 3, 4);
    data[0] = 'G';
    data[1] = 1;
    errors += test("legacy layout", data, 5, VERSION, 3, 4);
    data[1] = 2;
    data[3] = 9;
    errors += test("changed byte", data, 5, CHECKSUM, 3, 4);
    data[4] += 2;
    errors += test("oversize grid", data, 5, RANGE, 3, 4);
    return errors != 0;
}
