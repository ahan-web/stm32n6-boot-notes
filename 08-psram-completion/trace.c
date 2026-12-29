#include <stdbool.h>
#include <stdio.h>

enum event { MEMORY, CACHE, ROUTE, COPY, START, WAKE, DONE };
enum outcome { INCOMPLETE, BAD_ORDER, WAIT_EXPIRED, FINISHED };

static enum outcome replay(const enum event *events, size_t count)
{
    bool memory = false, cache = false, route = false;
    bool copied = false, running = false;
    for (size_t i = 0; i < count; ++i) {
        switch (events[i]) {
        case MEMORY: memory = true; break;
        case CACHE: cache = true; break;
        case ROUTE: route = true; break;
        case COPY:
            if (!memory) return BAD_ORDER;
            copied = true;
            break;
        case START:
            if (!copied || !cache || !route || running) return BAD_ORDER;
            running = true;
            break;
        case WAKE: break;
        case DONE:
            return running ? FINISHED : BAD_ORDER;
        }
    }
    return running ? WAIT_EXPIRED : INCOMPLETE;
}

int main(void)
{
    const struct {
        const char *name;
        enum event events[7];
        size_t count;
        enum outcome expected;
    } cases[] = {
        {"copy only", {MEMORY, COPY}, 2, INCOMPLETE},
        {"early copy", {COPY, MEMORY}, 2, BAD_ORDER},
        {"cache absent", {MEMORY, COPY, ROUTE, START}, 4, BAD_ORDER},
        {"route late", {MEMORY, COPY, CACHE, START, ROUTE}, 5, BAD_ORDER},
        {"old event", {DONE}, 1, BAD_ORDER},
        {"wake only", {CACHE, MEMORY, COPY, ROUTE, START, WAKE}, 6, WAIT_EXPIRED},
        {"job done", {MEMORY, COPY, CACHE, ROUTE, START, WAKE, DONE}, 7, FINISHED}
    };
    const char *labels[] = {"incomplete", "bad order", "timeout", "complete"};
    int errors = 0;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        enum outcome got = replay(cases[i].events, cases[i].count);
        printf("%s -> %s\n", cases[i].name, labels[got]);
        errors += got != cases[i].expected;
    }
    return errors != 0;
}
