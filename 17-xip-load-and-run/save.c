#include <stdbool.h>
#include <stdio.h>

enum execution { XIP, LRUN };
enum mode { OFF, INDIRECT, MAPPED };
enum result { FETCH, INTERRUPT, DATA, WRONG_MODE, BAD_READ, SAVED };

struct flash {
    enum mode mode;
    bool initialized;  /* What the indirect driver remembers. */
    int stored;
};

static void initialize(struct flash *f)
{
    if (!f->initialized && f->mode == OFF) {
        f->mode = INDIRECT;
        f->initialized = true;
    }
}

static enum result save(struct flash *f, enum execution code, bool mapped_irq,
                        bool mapped_data, int interval, bool corrupt)
{
    /* Would anything still need the window during the operation? */
    if (code == XIP) return FETCH;
    if (mapped_irq) return INTERRUPT;
    if (mapped_data) return DATA;

    initialize(f);
    if (f->mode != INDIRECT || !f->initialized) return WRONG_MODE;
    f->stored = 0;  /* Erased in this model. */
    f->stored = interval;

    /* Simulate a new boot with only the stored value retained. */
    struct flash next = {OFF, false, f->stored};
    initialize(&next);
    if (next.mode != INDIRECT) return WRONG_MODE;
    int readback = corrupt ? 0 : next.stored;
    return readback == interval ? SAVED : BAD_READ;
}

static int check(const char *label, enum result actual, enum result expected)
{
    static const char *const names[] = {
        "instruction fetch", "interrupt", "data reader",
        "wrong mode", "readback mismatch", "verified"
    };
    printf("%s -> %s\n", label, names[actual]);
    return actual != expected;
}

int main(void)
{
    struct flash f = {MAPPED, false, 0};
    int errors = 0;
    errors += check("XIP writer", save(&f, XIP, false, false, 3, false), FETCH);
    errors += check("RAM writer, NOR handler",
                    save(&f, LRUN, true, false, 3, false), INTERRUPT);
    errors += check("RAM writer, live weights",
                    save(&f, LRUN, false, true, 3, false), DATA);

    f.mode = OFF;
    errors += check("before inference",
                    save(&f, LRUN, false, false, 3, false), SAVED);

    /* Inference maps NOR, reads its weights and finishes. The driver
       still remembers the earlier indirect initialization. */
    f.mode = MAPPED;
    errors += check("stale ready flag",
                    save(&f, LRUN, false, false, 7, false), WRONG_MODE);
    errors += f.stored != 3;
    struct flash stopped = f;
    stopped.mode = OFF;
    errors += check("teardown only",
                    save(&stopped, LRUN, false, false, 7, false), WRONG_MODE);
    f.initialized = false;
    errors += check("flag cleared only",
                    save(&f, LRUN, false, false, 7, false), WRONG_MODE);

    f.mode = OFF;  /* Successful teardown, with the flag already clear. */
    errors += check("fresh indirect setup",
                    save(&f, LRUN, false, false, 7, false), SAVED);
    errors += f.stored != 7;
    errors += check("bad restart read",
                    save(&f, LRUN, false, false, 9, true), BAD_READ);
    return errors != 0;
}
