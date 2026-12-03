/* Tests for the Capture module alone: cc -std=c99 -Wall -Wextra test_capture.c capture.c && ./a.out */
#include <stdio.h>
#include <string.h>
#include "capture.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static int got_on, got_off, bad_order;
static uint32_t last_t, first_on_t;
static int last_part = -1, first_off_part = -1;
static int open_n[128];

static void tally(const CapEv *e, void *ctx)
{
    (void)ctx;
    if (e->t < last_t)
        bad_order++;
    last_t = e->t;
    last_part = e->part;
    if (e->on) {
        if (!got_on)
            first_on_t = e->t;
        got_on++;
        open_n[e->note]++;
    } else {
        if (!got_off)
            first_off_part = e->part;
        got_off++;
        open_n[e->note]--;
    }
}

static void tally_reset(void)
{
    got_on = got_off = bad_order = 0;
    last_t = first_on_t = 0;
    last_part = first_off_part = -1;
    memset(open_n, 0, sizeof open_n);
}

static int balanced(void)
{
    int n;
    for (n = 0; n < 128; n++)
        if (open_n[n])
            return 0;
    return 1;
}

int main(void)
{
    static Cap c;
    uint32_t from = 0;
    int i, notes;

    cap_clear(&c);
    CHECK(!cap_phrase(&c, 100, &from), "an empty ring has no phrase");

    /* two phrases: notes at 0..350, silence, notes from 1000 */
    for (i = 0; i < 4; i++) {
        cap_put(&c, (uint32_t)(i * 100), 60 + i, 1, 100, 1, -1);
        cap_put(&c, (uint32_t)(i * 100 + 50), 60 + i, 0, 0, 1, -1);
    }
    for (i = 0; i < 3; i++) {
        cap_put(&c, (uint32_t)(1000 + i * 100), 70 + i, 1, 90, 2, -1);
        cap_put(&c, (uint32_t)(1000 + i * 100 + 50), 70 + i, 0, 0, 2, -1);
    }
    CHECK(cap_phrase(&c, 400, &from) && from == 1000, "the last phrase starts after the silence");
    CHECK(cap_phrase(&c, 2000, &from) && from == 0, "a silence shorter than the gap: one phrase from the start");

    tally_reset();
    notes = cap_take(&c, 1000, 2000, -1, 0, tally, 0);
    CHECK(notes == 3 && got_on == 3 && got_off == 3 && balanced(), "the last phrase: three whole notes");
    CHECK(!bad_order && first_on_t == 1000, "in order of time, from the phrase's first note");

    /* a note-off whose note-on came before 'from' is left out; a note still held ends at now */
    cap_clear(&c);
    cap_put(&c, 10, 60, 1, 100, 1, -1);
    cap_put(&c, 30, 61, 1, 100, 1, -1);
    cap_put(&c, 40, 60, 0, 0, 1, -1);
    tally_reset();
    notes = cap_take(&c, 20, 500, 7, 0, tally, 0);
    CHECK(notes == 1 && got_on == 1 && got_off == 1 && balanced(), "a note cut by 'from' is left out, a held one ends");
    CHECK(last_t == 500, "the held note ends at now");
    CHECK(last_part == 1, "its note-off carries the note's part");

    /* a note-on twice without an off between: the first ends where the second starts, keeping its part */
    cap_clear(&c);
    cap_put(&c, 10, 64, 1, 100, 1, -1);
    cap_put(&c, 20, 64, 1, 100, 2, -1);
    cap_put(&c, 30, 64, 0, 0, 2, -1);
    tally_reset();
    notes = cap_take(&c, 0, 100, -1, 0, tally, 0);
    CHECK(notes == 2 && got_on == 2 && got_off == 2 && balanced(), "on, on, off: two whole notes");
    CHECK(first_off_part == 1, "re-triggered note's closing note-off keeps the first note's part");

    /* optional NULL out/callback arguments */
    CHECK(cap_phrase(&c, 100, 0) == 1, "cap_phrase with NULL from");
    CHECK(cap_take(&c, 0, 100, -1, 0, 0, 0) == 2, "cap_take with NULL emit counts notes");

    /* need_pos: notes played with no loop under them are left out */
    cap_clear(&c);
    cap_put(&c, 10, 60, 1, 100, 1, -1);
    cap_put(&c, 20, 60, 0, 0, 1, -1);
    cap_put(&c, 30, 62, 1, 100, 1, 5);
    cap_put(&c, 40, 62, 0, 0, 1, 15);
    tally_reset();
    notes = cap_take(&c, 0, 100, 25, 1, tally, 0);
    CHECK(notes == 1 && got_on == 1 && balanced(), "with need_pos only the note played over a loop");

    /* far more than the ring holds: the newest are kept, every note whole */
    cap_clear(&c);
    for (i = 0; i < 3000; i++)
        cap_put(&c, (uint32_t)i * 10u, 40 + (i >> 1) % 40, !(i & 1), 100, 1, -1);
    tally_reset();
    notes = cap_take(&c, 0, 40000, -1, 0, tally, 0);
    CHECK(notes == CAP_N / 2 && got_on == got_off && balanced() && !bad_order, "an overrun ring: the newest notes, whole");

    /* taken once, never again; a note played after, even in the same tick, is new */
    cap_clear(&c);
    cap_put(&c, 10, 60, 1, 100, 1, -1);
    cap_put(&c, 20, 60, 0, 0, 1, -1);
    cap_consume(&c);
    CHECK(!cap_phrase(&c, 100, &from), "after a take: nothing left");
    cap_put(&c, 20, 61, 1, 100, 1, -1);
    cap_put(&c, 30, 61, 0, 0, 1, -1);
    tally_reset();
    notes = cap_take(&c, 0, 100, -1, 0, tally, 0);
    CHECK(notes == 1 && first_on_t == 20 && balanced(), "the note played in the same tick is taken");
    cap_clear(&c);
    cap_put(&c, 10, 62, 1, 100, 1, -1);         /* held through a take */
    cap_consume(&c);
    cap_put(&c, 40, 62, 0, 0, 1, -1);
    tally_reset();
    notes = cap_take(&c, 0, 100, -1, 0, tally, 0);
    CHECK(notes == 0 && got_off == 0, "a held note's later note-off, its note-on taken: left out");

    /* a new loop's length: whole bars, doubled until the phrase fits */
    CHECK(cap_loop_len(0, 384, 128) == 384, "zero span: one bar");
    CHECK(cap_loop_len(1, 384, 128) == 384, "a short phrase: one bar");
    CHECK(cap_loop_len(384, 384, 128) == 384, "exactly a bar: one bar");
    CHECK(cap_loop_len(385, 384, 128) == 768, "just over a bar: two");
    CHECK(cap_loop_len(3 * 384, 384, 128) == 4 * 384, "three bars: four");
    CHECK(cap_loop_len(3 * 384, 384, 3) == 3 * 384, "non-power-of-two max_bars");
    CHECK(cap_loop_len(1000u * 384u, 384, 128) == 128u * 384u, "too long: max_bars");
    CHECK(cap_loop_len(100, 0, 128) == 0, "zero bar: zero");
    CHECK(cap_loop_len(100, 384, 0) == 0, "zero max_bars: zero");
    CHECK(cap_loop_len(0xFFFFFFFFu, 1, 0xFFFFFFFFu) == 0xFFFFFFFFu, "large max_bars: no overflow or loop");

    CHECK(sizeof(Cap) <= CAP_N * 9u + 16u, "compact SoA ring footprint");
    printf("capture module: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
