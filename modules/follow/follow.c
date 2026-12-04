/* Follow: tiny (12 B RAM) Auto-Follow Bass / Harmony Link between tracks (follow.h).
 * From fm1-lab modules/follow (MIT, see its README). */
#include "follow.h"

void follow_init(Follow *f, uint8_t ref_root_pc, uint8_t mode)
{
    uint8_t i;
    if (!f)
        return;
    for (i = 0u; i < (uint8_t)FOLLOW_MAX_PCS; i++)
        f->chord_pc[i] = 0u;
    f->chord_n = 0u;
    f->ref_root = (uint8_t)(ref_root_pc % 12u);
    f->mode = mode < (uint8_t)FOLLOW_MODE_COUNT ? mode : (uint8_t)FOLLOW_ROOT;
    for (i = 0u; i < 5u; i++)
        f->rsv[i] = 0u;
}

void follow_clear_chord(Follow *f)
{
    if (!f)
        return;
    f->chord_n = 0u;
}

void follow_set_chord(Follow *f, const uint8_t *notes, uint8_t n)
{
    uint8_t i, j, cnt = 0u;
    if (!f)
        return;
    if (!notes || n == 0u) {
        f->chord_n = 0u;
        return;
    }
    for (i = 0u; i < n && cnt < (uint8_t)FOLLOW_MAX_PCS; i++) {
        uint8_t pc = (uint8_t)((notes[i] & 127u) % 12u);
        int dup = 0;
        for (j = 0u; j < cnt; j++) {
            if (f->chord_pc[j] == pc) {
                dup = 1;
                break;
            }
        }
        if (!dup)
            f->chord_pc[cnt++] = pc;
    }
    f->chord_n = cnt;
}

static uint8_t clamp_note(int n, uint8_t lo, uint8_t hi)
{
    if (n < (int)lo)
        return lo;
    if (n > (int)hi)
        return hi;
    return (uint8_t)n;
}

static int nearest_in_set(const uint8_t *pcs, uint8_t npcs, int target, uint8_t lo, uint8_t hi)
{
    int best = -1, best_d = 999, n;
    uint8_t i;
    for (n = (int)lo; n <= (int)hi; n++) {
        uint8_t pc = (uint8_t)(n % 12);
        int hit = 0;
        for (i = 0u; i < npcs; i++) {
            if (pcs[i] == pc) {
                hit = 1;
                break;
            }
        }
        if (!hit)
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

uint8_t follow_map(const Follow *f, uint8_t note, uint8_t lo, uint8_t hi)
{
    int src = (int)(note & 127u);
    if (lo > 127u || hi > 127u || lo > hi)
        return (uint8_t)src;
    if (!f || f->chord_n == 0u)
        return clamp_note(src, lo, hi);

    if (f->mode == (uint8_t)FOLLOW_ROOT) {
        int d = (int)f->chord_pc[0] - (int)f->ref_root;
        int dst;
        if (d > 5)
            d -= 12;
        else if (d < -6)
            d += 12;
        dst = src + d;
        while (dst < (int)lo && dst + 12 <= (int)hi)
            dst += 12;
        while (dst > (int)hi && dst - 12 >= (int)lo)
            dst -= 12;
        return clamp_note(dst, lo, hi);
    }

    if (f->mode == (uint8_t)FOLLOW_FIFTH) {
        uint8_t rf[2];
        int res;
        rf[0] = f->chord_pc[0];
        rf[1] = (uint8_t)((f->chord_pc[0] + 7u) % 12u);
        res = nearest_in_set(rf, 2u, src, lo, hi);
        return res >= 0 ? (uint8_t)res : clamp_note(src, lo, hi);
    }

    {
        uint8_t npcs = f->chord_n <= (uint8_t)FOLLOW_MAX_PCS ? f->chord_n : (uint8_t)FOLLOW_MAX_PCS;
        int res = nearest_in_set(f->chord_pc, npcs, src, lo, hi);
        return res >= 0 ? (uint8_t)res : clamp_note(src, lo, hi);
    }
}
