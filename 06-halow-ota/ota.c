#include <stdbool.h>
#include <stdio.h>

enum release { SILENT, PREVIOUS, OFFERED };
enum result { IDLE, BLOCKED, NO_REQUEST, LENGTH, CRC, NO_RECORD,
              WAIT_RESET, APPLY_ERROR, UNKNOWN, DIFFERENT, CONFIRMED };
static const char *const labels[] = {
    "NO UPGRADE", "PREPARATION FAILED", "REQUEST FAILED", "LENGTH ERROR",
    "CRC MISMATCH", "NO PENDING RECORD", "RESET UNOBSERVED", "APPLY FAILED",
    "NO APP REPORT", "OTHER VERSION", "VERSION CONFIRMED"
};

struct attempt {
    bool newer, prepared, requested;
    size_t promised, received;
    bool crc_match, recorded, restarted, copied;
    enum release running;
};

static enum result review(struct attempt a)
{
    if (!a.newer)
        return IDLE;
    if (!a.prepared)
        return BLOCKED;
    if (!a.requested)
        return NO_REQUEST;
    if (!a.promised || a.received != a.promised)
        return LENGTH;
    if (!a.crc_match)
        return CRC;
    if (!a.recorded)
        return NO_RECORD;
    if (!a.restarted)
        return WAIT_RESET;
    if (!a.copied)
        return APPLY_ERROR;
    if (a.running == SILENT)
        return UNKNOWN;
    return a.running == OFFERED ? CONFIRMED : DIFFERENT;
}

static int probe(const char *name, enum result actual, enum result expected)
{
    int match = actual == expected;
    printf("%s -> %s%s\n", name, labels[actual], match ? "" : " !");
    return !match;
}

int main(void)
{
    struct attempt a = { .promised = 3 };
    int errors = probe("current release", review(a), IDLE);
    a.newer = true;
    errors += probe("storage unavailable", review(a), BLOCKED);
    a.prepared = true;
    errors += probe("pull failed", review(a), NO_REQUEST);
    a.requested = true;
    a.received = 2;
    errors += probe("short stream", review(a), LENGTH);
    a.received = 4;
    errors += probe("extra byte", review(a), LENGTH);
    a.received = a.promised;
    errors += probe("changed payload", review(a), CRC);
    a.crc_match = true;
    errors += probe("verified stream", review(a), NO_RECORD);
    a.recorded = true;
    errors += probe("reset requested", review(a), WAIT_RESET);
    a.restarted = true;
    errors += probe("copy rejected", review(a), APPLY_ERROR);
    a.copied = true;
    errors += probe("silent App", review(a), UNKNOWN);
    a.running = PREVIOUS;
    errors += probe("old App", review(a), DIFFERENT);
    a.running = OFFERED;
    errors += probe("expected App", review(a), CONFIRMED);
    return errors != 0;
}
