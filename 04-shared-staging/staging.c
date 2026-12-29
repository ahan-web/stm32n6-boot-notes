#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum source { USB, RADIO };
enum kind { UNKNOWN, APP, DATA };
enum result { INCOMPLETE, BAD_TARGET, BAD_LENGTH, PARTIAL, INSTALLED };
static const char *const labels[] = {
    "INCOMPLETE", "TARGET REJECTED", "LENGTH REJECTED", "PARTIAL COPY", "APPLIED"
};

struct slot {
    enum source from;
    enum kind intended, header;
    size_t declared, received;
    bool pending;
};

static enum result apply(struct slot *s, char *app, char *data, size_t writable)
{
    const char payload[] = "new";
    if (!s->pending)
        return INCOMPLETE;
    if ((s->header != APP && s->header != DATA) || s->header != s->intended)
        return BAD_TARGET;
    if (!s->declared || s->declared != s->received || s->declared > sizeof payload - 1)
        return BAD_LENGTH;

    char *dest = s->header == APP ? app : data;
    for (size_t i = 0; i < s->declared; ++i) {
        if (i == writable)
            return PARTIAL;
        dest[i] = payload[i];
    }
    s->pending = false;
    return INSTALLED;
}

static int probe(struct slot s, size_t writable, enum result expected,
                 const char *expected_app, const char *expected_data)
{
    char app[] = "old", data[] = "old";
    enum result actual = apply(&s, app, data, writable);
    int match = actual == expected && s.pending == (expected == PARTIAL ||
                expected == BAD_LENGTH || expected == BAD_TARGET) &&
                !strcmp(app, expected_app) && !strcmp(data, expected_data);
    printf("%s -> %s, App=%s Data=%s pending=%s%s\n",
           s.from == USB ? "USB" : "radio", labels[actual], app, data,
           s.pending ? "yes" : "no", match ? "" : " !");
    return !match;
}

int main(void)
{
    struct slot s = { USB, APP, APP, 3, 3, true };
    int errors = probe(s, 3, INSTALLED, "new", "old");
    s.from = RADIO;
    errors += probe(s, 3, INSTALLED, "new", "old");
    errors += probe(s, 1, PARTIAL, "nld", "old");
    s.pending = false;
    errors += probe(s, 3, INCOMPLETE, "old", "old");
    s.pending = true;
    s.received = 2;
    errors += probe(s, 3, BAD_LENGTH, "old", "old");
    s.declared = s.received = 4;
    errors += probe(s, 3, BAD_LENGTH, "old", "old");
    s.declared = s.received = 3;
    s.header = UNKNOWN;
    errors += probe(s, 3, BAD_TARGET, "old", "old");
    s.header = DATA;
    errors += probe(s, 3, BAD_TARGET, "old", "old");
    s.intended = DATA;
    errors += probe(s, 3, INSTALLED, "old", "new");
    return errors != 0;
}
