/* Host unit tests for modules/chords. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_chords.c chords.c && ./a.out */
#include <stdio.h>
#include "chords.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

int main(void)
{
    Chords c;
    ChordOut out;
    uint8_t n;

    CHECK(sizeof(Chords) == 12u, "sizeof(Chords) == 12 bytes");
    chords_init(NULL, 0, 0, 0);
    chords_reset_vl(NULL);
    chords_init(&c, 0, CHORD_MAJ, CHORD_TRIAD);

    /* Invalid guards */
    CHECK(chords_build(NULL, 0, 4, 36, 84, 0, &out) == 0u, "rejects NULL Chords");
    CHECK(chords_build(&c, 0, 4, 36, 84, 0, NULL) == 0u, "rejects NULL out");
    CHECK(chords_build(&c, 0, 4, 84, 36, 0, &out) == 0u, "rejects lo > hi");
    CHECK(chords_build(&c, 0, 10, 36, 84, 0, &out) == 0u, "rejects base_oct > 9");

    /* C major triad: C4(60), E4(64), G4(67) */
    n = chords_build(&c, 0, 4, 36, 84, 12u, &out);
    CHECK(n == 3u && out.note[0] == 60u && out.note[1] == 64u && out.note[2] == 67u,
          "C major triad is 60, 64, 67");
    CHECK(out.delay[0] == 0u && out.delay[1] == 12u && out.delay[2] == 24u,
          "strum delays scale linearly");

    /* Voice leading: V chord (G major: G, B, D) should invert close to C4..G4 (59, 62, 67)
     * even when hi=72 would clamp unclamped D5(74) */
    n = chords_build(&c, 4, 4, 48, 72, 0u, &out);
    CHECK(n == 3u && out.note[0] == 59u && out.note[1] == 62u && out.note[2] == 67u,
          "G major voice-leads smoothly to 59, 62, 67 without clamping corruption");

    /* Reset voice leading + Dorian 7th (D Dorian i7 = D4, F4, A4, C5 -> 62, 65, 69, 72) */
    chords_init(&c, 2, CHORD_DOR, CHORD_SEVENTH);
    n = chords_build(&c, 0, 4, 36, 84, 0u, &out);
    CHECK(n == 4u && out.note[0] == 62u && out.note[1] == 65u && out.note[2] == 69u && out.note[3] == 72u,
          "D Dorian 7th is 62, 65, 69, 72");

    /* Sus2 and Power styles */
    chords_init(&c, 0, CHORD_MAJ, CHORD_SUS2);
    n = chords_build(&c, 0, 4, 36, 84, 0u, &out);
    CHECK(n == 3u && out.note[0] == 60u && out.note[1] == 62u && out.note[2] == 67u,
          "C sus2 is 60, 62, 67");

    chords_init(&c, 0, CHORD_MIN, CHORD_POWER);
    n = chords_build(&c, 0, 4, 36, 84, 0u, &out);
    CHECK(n == 3u && out.note[0] == 60u && out.note[1] == 67u && out.note[2] == 72u,
          "C power chord is 60, 67, 72");

    /* Strum overflow saturates safely */
    n = chords_build(&c, 0, 4, 36, 84, UINT32_MAX, &out);
    CHECK(n == 3u && out.delay[0] == 0u && out.delay[1] == UINT32_MAX && out.delay[2] == UINT32_MAX,
          "strum delay saturates on overflow");

    printf("chords: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
