#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct block {
    unsigned char bytes[3];
};

enum pool { NOR, PSRAM };
enum result {
    MATCH, DENIED, WRONG_POOL, WRONG_BYTES, NO_ACCESS, EXPIRED, WRONG_BUFFER
};

static enum result mcu(enum pool generated, bool shift, bool writable, bool npu_path)
{
    const unsigned char image[] = {9, 2, 5, 8};  /* Header, then payload. */
    struct block memory[2] = {0};
    const enum pool destination = PSRAM;
    memcpy(memory[NOR].bytes, image + 1, sizeof memory[NOR].bytes);
    /* CPU permissions do not redirect the generated reference. */
    const bool cpu_writable[] = {false, writable};
    if (!cpu_writable[destination]) return DENIED;
    memcpy(memory[destination].bytes, image + (shift ? 0 : 1),
           sizeof memory[destination].bytes);

    if (!npu_path) return NO_ACCESS;
    if (memcmp(memory[generated].bytes, memory[NOR].bytes,
               sizeof memory[NOR].bytes) != 0)
        return WRONG_BYTES;
    return generated == destination ? MATCH : WRONG_POOL;
}

struct dma_mapping {
    const struct block *backing;
    bool active;
};

static enum result linux_copy(bool reachable, bool unmap_early, bool use_user)
{
    struct block first = {{2, 5, 8}}, second;
    struct block *page = &first;
    struct block **const user = &page;  /* Stable virtual reference. */
    second = **user;
    page = &second;
    if (*user != &second || memcmp((*user)->bytes, first.bytes, sizeof first.bytes))
        return WRONG_BYTES;

    struct block kernel = **user;
    if (!reachable) return NO_ACCESS;
    struct dma_mapping dma = {&kernel, true};
    (*user)->bytes[0] = 0;  /* Caller reuses its buffer after submission. */
    if (unmap_early) dma.active = false;

    if (!dma.active) return EXPIRED;
    const struct block *device = use_user ? *user : dma.backing;
    if (device != &kernel) return WRONG_BUFFER;
    if (memcmp(device->bytes, first.bytes, sizeof first.bytes)) return WRONG_BYTES;
    dma.active = false;  /* Completion allows the driver to unmap. */
    return MATCH;
}

static int check(const char *label, enum result actual, enum result expected)
{
    static const char *const names[] = {
        "match", "CPU write denied",
        "equal bytes, stale pool", "wrong payload",
        "unreachable", "expired mapping", "wrong buffer"
    };
    printf("%s -> %s\n", label, names[actual]);
    return actual != expected;
}

int main(void)
{
    int errors = 0;
    errors += check("regenerated pool", mcu(PSRAM, false, true, true), MATCH);
    errors += check("old NOR reference", mcu(NOR, false, true, true), WRONG_POOL);
    errors += check("header copied", mcu(PSRAM, true, true, true), WRONG_BYTES);
    errors += check("MPU read-only", mcu(PSRAM, false, false, true), DENIED);
    errors += check("NPU path closed", mcu(PSRAM, false, true, false), NO_ACCESS);
    errors += check("migration and DMA", linux_copy(true, false, false), MATCH);
    errors += check("mapping failed", linux_copy(false, false, false), NO_ACCESS);
    errors += check("early unmap", linux_copy(true, true, false), EXPIRED);
    errors += check("user reference", linux_copy(true, false, true), WRONG_BUFFER);
    return errors != 0;
}
