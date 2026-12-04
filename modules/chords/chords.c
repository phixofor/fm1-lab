/* Chords: tiny (12 B RAM) one-finger chord generator with voice leading and strum (chords.h).
 * From fm1-lab modules/chords (MIT, see its README). */
#include "chords.h"

static const uint8_t SCALES[CHORD_SCALE_COUNT][7] = {
    {0u, 2u, 4u, 5u, 7u, 9u, 11u},  /* CHORD_MAJ */
    {0u, 2u, 3u, 5u, 7u, 8u, 10u},  /* CHORD_MIN */
    {0u, 2u, 3u, 5u, 7u, 9u, 10u}   /* CHORD_DOR */
};

void chords_init(Chords *c, uint8_t root_pc, uint8_t scale, uint8_t style)
{
    uint8_t i;
    if (!c)
        return;
    c->root_pc = (uint8_t)(root_pc % 12u);
    c->scale = scale < (uint8_t)CHORD_SCALE_COUNT ? scale : 0u;
    c->style = style < (uint8_t)CHORD_STYLE_COUNT ? style : 0u;
    c->has_prev = 0u;
    c->prev_n = 0u;
    for (i = 0u; i < (uint8_t)CHORD_MAX_NOTES; i++)
        c->prev[i] = 0u;
    c->rsv[0] = c->rsv[1] = c->rsv[2] = 0u;
}

void chords_reset_vl(Chords *c)
{
    if (!c)
        return;
    c->has_prev = 0u;
    c->prev_n = 0u;
}

/* Find MIDI note with pitch class pc in lo..hi closest to target; returns -1 if none in lo..hi. */
static int nearest_pc(uint8_t pc, int target, uint8_t lo, uint8_t hi)
{
    int best = -1, best_d = 999, n;
    for (n = (int)lo; n <= (int)hi; n++) {
        if ((uint8_t)(n % 12) != pc)
            continue;
        {
            int d = n >= target ? n - target : target - n;
            if (d < best_d) {
                best_d = d;
                best = n;
            }
        }
    }
    return best;
}

static uint8_t clamp_note(int n, uint8_t lo, uint8_t hi)
{
    if (n < (int)lo)
        return lo;
    if (n > (int)hi)
        return hi;
    return (uint8_t)n;
}

static void sort_u8(uint8_t *a, uint8_t n)
{
    uint8_t i, j;
    for (i = 1u; i < n; i++) {
        uint8_t v = a[i];
        j = i;
        while (j > 0u && a[j - 1u] > v) {
            a[j] = a[j - 1u];
            j--;
        }
        a[j] = v;
    }
}

uint8_t chords_build(Chords *c, uint8_t degree, uint8_t base_oct, uint8_t lo, uint8_t hi,
                     uint32_t strum_ticks, ChordOut *out)
{
    static const uint8_t OFF_TRIAD[3]   = {0u, 2u, 4u};
    static const uint8_t OFF_SEVENTH[4] = {0u, 2u, 4u, 6u};
    static const uint8_t OFF_SUS2[3]    = {0u, 1u, 4u};
    const uint8_t *sc;
    int unclamped[CHORD_MAX_NOTES];
    uint8_t raw[CHORD_MAX_NOTES], n = 0u, i;
    int base, center;

    if (!c || !out || lo > 127u || hi > 127u || lo > hi || base_oct > 9u)
        return 0u;
    sc = SCALES[c->scale < (uint8_t)CHORD_SCALE_COUNT ? c->scale : 0u];
    base = (int)(base_oct + 1u) * 12 + (int)c->root_pc; /* base_oct=4, root=0 -> 60 (C4) */
    degree = (uint8_t)(degree % 7u);

    if (c->style == (uint8_t)CHORD_POWER) {
        int r = base + (int)sc[degree];
        unclamped[0] = r;
        unclamped[1] = r + 7;
        unclamped[2] = r + 12;
        n = 3u;
    } else {
        const uint8_t *offs = OFF_TRIAD;
        n = 3u;
        if (c->style == (uint8_t)CHORD_SEVENTH) {
            offs = OFF_SEVENTH;
            n = 4u;
        } else if (c->style == (uint8_t)CHORD_SUS2) {
            offs = OFF_SUS2;
            n = 3u;
        }
        for (i = 0u; i < n; i++) {
            uint8_t idx = (uint8_t)(degree + offs[i]);
            int oct_bump = (idx >= 7u) ? 12 : 0;
            unclamped[i] = base + (int)sc[idx % 7u] + oct_bump;
        }
    }

    for (i = 0u; i < n; i++)
        raw[i] = clamp_note(unclamped[i], lo, hi);

    /* Voice leading: derive pitch class from unclamped note so clamping never corrupts harmony */
    if (c->has_prev && c->prev_n > 0u && c->style != (uint8_t)CHORD_POWER) {
        int sum = 0;
        for (i = 0u; i < c->prev_n; i++)
            sum += (int)c->prev[i];
        center = sum / (int)c->prev_n;
        for (i = 0u; i < n; i++) {
            uint8_t pc = (uint8_t)(((unclamped[i] % 12) + 12) % 12);
            int vl = nearest_pc(pc, center, lo, hi);
            if (vl >= 0)
                raw[i] = (uint8_t)vl;
        }
    }

    sort_u8(raw, n);

    /* Deduplicate identical notes (can happen on very narrow lo..hi) */
    {
        uint8_t u = 0u;
        for (i = 0u; i < n; i++) {
            if (u == 0u || raw[i] != raw[u - 1u])
                raw[u++] = raw[i];
        }
        n = u;
    }

    out->n = n;
    out->rsv[0] = out->rsv[1] = out->rsv[2] = 0u;
    for (i = 0u; i < n; i++) {
        out->note[i] = raw[i];
        out->delay[i] = (strum_ticks && i > 0u && strum_ticks > UINT32_MAX / i)
                            ? UINT32_MAX
                            : (uint32_t)i * strum_ticks;
        c->prev[i] = raw[i];
    }
    for (i = n; i < (uint8_t)CHORD_MAX_NOTES; i++) {
        out->note[i] = 0u;
        out->delay[i] = 0u;
        c->prev[i] = 0u;
    }
    c->prev_n = n;
    c->has_prev = (n > 0u) ? 1u : 0u;
    return n;
}
