#include <stdbool.h>
#include <stdio.h>

enum result { LEASE, SOCKET, CURSOR, SHORT, CORRUPT, FRAME };
static const char *const labels[] = {
    "NO LEASE", "NO SOCKET", "EXTRA ADVANCE", "SHORT FRAME", "WRONG BYTE", "FRAME OK"
};

static enum result inspect(bool lease, bool connected, const char *input,
                           bool double_count)
{
    const char expected[] = { 'A', '\n', 'B' };
    char ring[8] = { 0 };
    size_t start = sizeof ring - 1;
    size_t write = start;
    size_t arrivals = 0;

    if (!lease)
        return LEASE;
    if (!connected)
        return SOCKET;
    while (*input) {
        ring[write++ % sizeof ring] = *input++;
        ++arrivals;
        if (double_count)
            ++write;
    }
    if (write - start != arrivals)
        return CURSOR;
    if (arrivals < sizeof expected)
        return SHORT;
    size_t read = start;
    for (size_t i = 0; i < sizeof expected; ++i) {
        if (ring[read++ % sizeof ring] != expected[i])
            return CORRUPT;
    }
    return FRAME;
}

static int probe(const char *name, enum result actual, enum result expected)
{
    int match = actual == expected;
    printf("%s -> %s%s\n", name, labels[actual], match ? "" : " !");
    return !match;
}

int main(void)
{
    const char sample[] = "A\nB";
    int errors = probe("bridge investigation", inspect(false, false, "", false), LEASE);
    errors += probe("lease alone", inspect(true, false, "", false), SOCKET);
    errors += probe("wrap with newline", inspect(true, true, sample, false), FRAME);
    errors += probe("two counts", inspect(true, true, sample, true), CURSOR);
    errors += probe("early end", inspect(true, true, "A\n", false), SHORT);
    errors += probe("same size", inspect(true, true, "A\nC", false), CORRUPT);
    return errors != 0;
}
