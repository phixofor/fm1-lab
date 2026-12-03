/* Tests for the Markov module: cc -std=c99 -Wall -Wextra test_markov.c markov.c && ./a.out */
#include <stdio.h>
#include "markov.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

typedef struct {
    int n;
    uint8_t notes[64];
    uint32_t dts[64];
    uint8_t vels[64];
} Rec;

static void record(uint32_t dt, uint8_t note, uint8_t vel, void *ctx)
{
    Rec *r = ctx;
    if (r->n < 64) {
        r->dts[r->n] = dt;
        r->notes[r->n] = note;
        r->vels[r->n] = vel;
    }
    r->n++;
}

int main(void)
{
    static Markov m;
    Rec r;
    int i, ok;

    CHECK(sizeof(Markov) <= 256u, "Markov fits in <= 256 bytes of RAM");

    markov_init(&m, 42);
    r.n = 0;
    CHECK(markov_reply(&m, 60, 96, 4, record, &r) == 0 && r.n == 0, "empty model emits nothing");

    /* Feed a strict C -> E -> G -> C arpeggio at eighth notes (48 ticks @ 96 TPQN) */
    for (i = 0; i < 12; i++) {
        static const int arp[3] = {60, 64, 67};
        markov_feed(&m, (uint32_t)(i * 48), 96, arp[i % 3], 100);
    }

    r.n = 0;
    CHECK(markov_reply(&m, 60, 96, 6, record, &r) == 6 && r.n == 6, "emits requested note count");
    ok = 1;
    for (i = 0; i < 6; i++) {
        int expected_pc = (i % 3 == 0) ? 4 : (i % 3 == 1) ? 7 : 0; /* E, G, C, E, G, C */
        if (r.notes[i] % 12 != expected_pc || r.dts[i] != 48u)
            ok = 0;
        if (r.notes[i] < 60 || r.notes[i] > 67 || r.vels[i] < 1 || r.vels[i] > 127)
            ok = 0;
    }
    CHECK(ok, "follows deterministic learned pitch-class and rhythm transitions");

    /* Out-of-range seed still picks matching pitch class inside lo..hi */
    r.n = 0;
    CHECK(markov_reply(&m, 12, 96, 1, record, &r) == 1 && r.notes[0] == 64,
          "out-of-range seed resolves to matching pitch class in lo..hi");

    /* NULL emit still counts */
    CHECK(markov_reply(&m, 60, 96, 5, 0, 0) == 5, "NULL emit counts generated notes");

    /* Saturation aging: feed 520 alternating notes so both pitch rows and IOI saturate and halve */
    markov_init(&m, 7);
    for (i = 0; i < 520; i++)
        markov_feed(&m, (uint32_t)(i * 24), 96, (i & 1) ? 62 : 60, 80);
    CHECK(m.pc[0][2] == 132 && m.pc[2][0] == 131 && m.ioi[0][0] == 134,
          "saturation aging halves pitch-class and IOI rows without wraparound");

    /* Unsupported beat (> UINT32_MAX / 4) is rejected without emitting */
    CHECK(markov_reply(&m, 60, UINT32_MAX, 4, record, &r) == 0, "overflowing beat rejected");

    /* Phrase break prevents spurious transition */
    markov_init(&m, 9);
    markov_feed(&m, 0, 96, 60, 100);
    markov_break(&m);
    markov_feed(&m, 48, 96, 61, 100);
    CHECK(m.pc[0][1] == 0, "markov_break prevents transition across phrases");

    printf("markov module: %d checks, %d failed (sizeof(Markov)=%u B)\n",
           checks, fails, (unsigned)sizeof(Markov));
    return fails ? 1 : 0;
}
