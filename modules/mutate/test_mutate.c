/* Host unit tests for modules/mutate. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_mutate.c mutate.c && ./a.out */
#include <stdio.h>
#include <string.h>
#include "mutate.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

static uint8_t active_count(const MutStep *s, uint8_t len)
{
    uint8_t i, n = 0u;
    for (i = 0u; i < len; i++)
        if (s[i].active)
            n++;
    return n;
}

int main(void)
{
    Mutate m, m2;
    MutStep s[16], s2[16];
    uint8_t i, n;

    /* 1. Size & init */
    CHECK(sizeof(Mutate) == 8u, "sizeof(Mutate) == 8 bytes");
    mutate_init(NULL, 0u);
    mutate_init(&m, 0u);
    CHECK(m.rng != 0u, "seed 0 uses non-zero default");

    /* 2. Invalid / empty guards */
    memset(s, 0, sizeof s);
    CHECK(mutate_apply(NULL, s, 16, 1, MUT_ALL, 36, 84) == 0u, "rejects NULL Mutate");
    CHECK(mutate_apply(&m, NULL, 16, 1, MUT_ALL, 36, 84) == 0u, "rejects NULL steps");
    CHECK(mutate_apply(&m, s, 0, 1, MUT_ALL, 36, 84) == 0u, "rejects len == 0");
    CHECK(mutate_apply(&m, s, MUT_MAX_STEPS + 1u, 1, MUT_ALL, 36, 84) == 0u, "rejects len > max");
    CHECK(mutate_apply(&m, s, 16, 0, MUT_ALL, 36, 84) == 0u, "rejects amount == 0");
    CHECK(mutate_apply(&m, s, 16, 1, MUT_ALL, 84, 36) == 0u, "rejects lo > hi");
    CHECK(mutate_apply(&m, s, 16, 1, MUT_ALL, 36, 128) == 0u, "rejects hi > 127");
    CHECK(mutate_apply(&m, s, 16, 1, MUT_ALL, 36, 84) == 0u, "empty loop returns 0");

    /* 3. Ghost hit adds a soft note on an empty step */
    s[0] = (MutStep){1, 60, 100, 0};
    mutate_init(&m, 42u);
    n = mutate_apply(&m, s, 16, 1, MUT_GHOST, 36, 84);
    CHECK(n == 1u && active_count(s, 16) == 2u, "ghost adds 1 active step");
    for (i = 1u; i < 16u; i++) {
        if (s[i].active) {
            CHECK(s[i].note == 60u && s[i].vel >= 35u && s[i].vel <= 55u,
                  "ghost copies pitch and scales velocity 35..55%");
            break;
        }
    }

    /* 4. Octave shift stays within lo..hi and is suppressed by MUT_DRUM */
    memset(s, 0, sizeof s);
    s[0] = (MutStep){1, 60, 100, 0};
    mutate_init(&m, 7u);
    n = mutate_apply(&m, s, 16, 1, MUT_OCTAVE, 48, 72);
    CHECK(n == 1u && (s[0].note == 48u || s[0].note == 72u), "octave shifts by +/-12 within lo..hi");
    n = mutate_apply(&m, s, 16, 1, MUT_OCTAVE | MUT_DRUM, 36, 84);
    CHECK(n == 0u, "MUT_DRUM suppresses MUT_OCTAVE");
    s[0] = (MutStep){1, 0, 100, 0};
    CHECK(mutate_apply(&m, s, 16, 1, MUT_OCTAVE, 36, 84) == 0u && s[0].note == 0u,
          "octave rejects out-of-range destination");

    /* 5. Drop never empties a 1-note loop and prefers last quarter */
    memset(s, 0, sizeof s);
    s[0] = (MutStep){1, 60, 100, 0};
    CHECK(mutate_apply(&m, s, 16, 1, MUT_DROP, 36, 84) == 0u && s[0].active == 1u,
          "drop never empties last active step");
    s[14] = (MutStep){1, 64, 90, 0};
    CHECK(mutate_apply(&m, s, 16, 1, MUT_DROP, 36, 84) == 1u && s[0].active == 1u && s[14].active == 0u,
          "drop prefers last quarter and keeps step 0 anchored");

    /* 6. Velocity nudge stays within 1..127 and actually changes velocity */
    memset(s, 0, sizeof s);
    s[0] = (MutStep){1, 60, 127, 0};
    n = mutate_apply(&m, s, 16, 1, MUT_VEL, 36, 84);
    CHECK(n == 1u && s[0].vel >= 1u && s[0].vel < 127u, "velocity nudge clamps and moves off ceiling");

    /* 7. Determinism with same seed */
    memset(s, 0, sizeof s);
    s[0] = (MutStep){1, 60, 100, 0};
    s[4] = (MutStep){1, 64, 96, 0};
    s[8] = (MutStep){1, 67, 100, 0};
    s[12] = (MutStep){1, 72, 92, 0};
    memcpy(s2, s, sizeof s);
    mutate_init(&m, 999u);
    mutate_init(&m2, 999u);
    CHECK(mutate_apply(&m, s, 16, 3, MUT_ALL, 36, 84) == 3u, "applies 3 variations");
    CHECK(mutate_apply(&m2, s2, 16, 3, MUT_ALL, 36, 84) == 3u, "applies 3 variations (copy)");
    CHECK(memcmp(s, s2, sizeof s) == 0, "deterministic for identical seed");

    printf("mutate: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
