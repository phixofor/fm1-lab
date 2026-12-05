/* Host unit tests for modules/follow. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_follow.c follow.c && ./a.out */
#include <stdio.h>
#include "follow.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

int main(void)
{
    Follow f;
    const uint8_t f_maj[3] = {65u, 69u, 72u};   /* F4, A4, C5 -> pcs 5, 9, 0 */
    const uint8_t g_maj[3] = {67u, 71u, 74u};   /* G4, B4, D5 -> pcs 7, 11, 2 */
    const uint8_t dup_c[4] = {60u, 72u, 64u, 67u};

    CHECK(sizeof(Follow) == 12u, "sizeof(Follow) == 12 bytes");

    /* NULL & pass-through guards */
    follow_init(NULL, 0, FOLLOW_ROOT);
    follow_set_chord(NULL, f_maj, 3);
    follow_clear_chord(NULL);
    CHECK(follow_map(NULL, 48, 24, 72) == 48u, "NULL Follow passes note through");
    follow_init(&f, 0, FOLLOW_ROOT);
    CHECK(follow_map(&f, 48, 24, 72) == 48u, "empty chord passes note through");
    CHECK(follow_map(&f, 48, 72, 24) == 48u, "invalid lo > hi returns masked note");

    /* Deduplication of pitch classes */
    follow_set_chord(&f, dup_c, 4);
    CHECK(f.chord_n == 3u && f.chord_pc[0] == 0u && f.chord_pc[1] == 4u && f.chord_pc[2] == 7u,
          "deduplicates pitch classes preserving root first");

    /* FOLLOW_ROOT: C pattern (C3=48, G3=55) transposed to F major (+5 -> F3=53, C4=60) */
    follow_set_chord(&f, f_maj, 3);
    CHECK(follow_map(&f, 48, 36, 72) == 53u && follow_map(&f, 55, 36, 72) == 60u,
          "FOLLOW_ROOT transposes C->F (+5)");

    /* FOLLOW_ROOT: C pattern transposed to G major (shortest delta -5 -> G2=43, D3=50) */
    follow_set_chord(&f, g_maj, 3);
    CHECK(follow_map(&f, 48, 36, 72) == 43u && follow_map(&f, 55, 36, 72) == 50u,
          "FOLLOW_ROOT uses shortest delta C->G (-5)");

    /* FOLLOW_FIFTH: snaps to nearest F(5) or C(0) */
    follow_init(&f, 0, FOLLOW_FIFTH);
    follow_set_chord(&f, f_maj, 3);
    CHECK(follow_map(&f, 48, 36, 72) == 48u, "FOLLOW_FIFTH keeps C3 (fifth of F)");
    CHECK(follow_map(&f, 52, 36, 72) == 53u, "FOLLOW_FIFTH snaps E3 -> F3 (root)");

    /* FOLLOW_CHORD: snaps to nearest tone in F major (F=5, A=9, C=0) */
    follow_init(&f, 0, FOLLOW_CHORD);
    follow_set_chord(&f, f_maj, 3);
    CHECK(follow_map(&f, 56, 36, 72) == 57u, "FOLLOW_CHORD snaps G#3 -> A3");
    CHECK(follow_map(&f, 59, 36, 72) == 60u, "FOLLOW_CHORD snaps B3 -> C4");

    /* Clear chord returns to pass-through */
    follow_clear_chord(&f);
    CHECK(follow_map(&f, 56, 36, 72) == 56u, "clear_chord restores pass-through");

    printf("follow: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
