/* Mutate: tiny (8 B RAM) one-button musical loop variation generator (mutate.h).
 * From fm1-lab modules/mutate (MIT, see its README). */
#include "mutate.h"

static uint32_t xorshift32(Mutate *m)
{
    uint32_t x = m->rng ? m->rng : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    m->rng = x;
    return x;
}

static uint8_t clamp_u8(int v, uint8_t lo, uint8_t hi)
{
    if (v < (int)lo)
        return lo;
    if (v > (int)hi)
        return hi;
    return (uint8_t)v;
}

void mutate_init(Mutate *m, uint32_t seed)
{
    if (!m)
        return;
    m->rng = seed ? seed : 0x9E3779B9u;
    m->rsv[0] = m->rsv[1] = m->rsv[2] = m->rsv[3] = 0u;
}

static uint8_t count_active(const MutStep *steps, uint8_t len)
{
    uint8_t i, n = 0u;
    for (i = 0u; i < len; i++)
        if (steps[i].active)
            n++;
    return n;
}

static int try_ghost(Mutate *m, MutStep *steps, uint8_t len)
{
    uint8_t empty[MUT_MAX_STEPS], act[MUT_MAX_STEPS];
    uint8_t ne = 0u, na = 0u, i, dst, src;
    uint32_t r;
    int v;
    for (i = 0u; i < len; i++) {
        if (steps[i].active)
            act[na++] = i;
        else
            empty[ne++] = i;
    }
    if (!ne || !na)
        return 0;
    r = xorshift32(m);
    dst = empty[r % ne];
    src = act[(r >> 8) % na];
    v = (int)((uint32_t)steps[src].vel * (35u + ((r >> 16) % 21u)) / 100u);
    steps[dst].active = 1u;
    steps[dst].note = (uint8_t)(steps[src].note & 127u);
    steps[dst].vel = clamp_u8(v, 1u, 127u);
    return 1;
}

static int try_octave(Mutate *m, MutStep *steps, uint8_t len, uint8_t lo, uint8_t hi)
{
    uint8_t cand[MUT_MAX_STEPS], nc = 0u, i, idx;
    uint32_t r;
    int n, up, dn;
    for (i = 0u; i < len; i++) {
        if (!steps[i].active)
            continue;
        n = (int)(steps[i].note & 127u);
        up = (n + 12 >= (int)lo && n + 12 <= (int)hi);
        dn = (n - 12 >= (int)lo && n - 12 <= (int)hi);
        if (up || dn)
            cand[nc++] = i;
    }
    if (!nc)
        return 0;
    r = xorshift32(m);
    idx = cand[r % nc];
    n = (int)(steps[idx].note & 127u);
    up = (n + 12 >= (int)lo && n + 12 <= (int)hi);
    dn = (n - 12 >= (int)lo && n - 12 <= (int)hi);
    if (up && dn)
        steps[idx].note = (uint8_t)((r & 0x100u) ? (n + 12) : (n - 12));
    else if (up)
        steps[idx].note = (uint8_t)(n + 12);
    else
        steps[idx].note = (uint8_t)(n - 12);
    return 1;
}

static int try_drop(Mutate *m, MutStep *steps, uint8_t len)
{
    uint8_t late[MUT_MAX_STEPS], all[MUT_MAX_STEPS];
    uint8_t nl = 0u, na = 0u, i, q_start;
    uint32_t r;
    if (count_active(steps, len) <= 1u)
        return 0;                               /* never empty the loop */
    q_start = (uint8_t)((uint32_t)len * 3u / 4u);
    for (i = 0u; i < len; i++) {
        if (!steps[i].active)
            continue;
        all[na++] = i;
        if (i >= q_start && i > 0u)             /* prefer last quarter, keep step 0 anchored */
            late[nl++] = i;
    }
    r = xorshift32(m);
    if (nl)
        steps[late[r % nl]].active = 0u;
    else {
        /* avoid step 0 if other active steps exist */
        uint8_t idx = all[r % na];
        if (idx == 0u && na > 1u)
            idx = all[1u + ((r >> 8) % (na - 1u))];
        steps[idx].active = 0u;
    }
    return 1;
}

static int try_vel(Mutate *m, MutStep *steps, uint8_t len)
{
    uint8_t act[MUT_MAX_STEPS], na = 0u, i, idx;
    uint32_t r;
    int delta, cur, nv;
    for (i = 0u; i < len; i++)
        if (steps[i].active)
            act[na++] = i;
    if (!na)
        return 0;
    r = xorshift32(m);
    idx = act[r % na];
    delta = 10 + (int)((r >> 8) % 15u);         /* 10..24 */
    if (r & 0x10000u)
        delta = -delta;
    cur = (int)clamp_u8((int)steps[idx].vel, 1u, 127u);
    nv = (int)clamp_u8(cur + delta, 1u, 127u);
    if (nv == cur)
        nv = (int)clamp_u8(cur - delta, 1u, 127u);
    steps[idx].vel = (uint8_t)nv;
    return 1;
}

uint8_t mutate_apply(Mutate *m, MutStep *steps, uint8_t len, uint8_t amount,
                     uint8_t flags, uint8_t lo, uint8_t hi)
{
    uint8_t ops[4], nops = 0u, applied = 0u, k;
    uint8_t eff_flags = flags ? flags : (uint8_t)MUT_ALL;
    if (!m || !steps || len == 0u || len > (uint8_t)MUT_MAX_STEPS || amount == 0u)
        return 0u;
    if (lo > 127u || hi > 127u || lo > hi)
        return 0u;
    if (count_active(steps, len) == 0u)
        return 0u;
    if (eff_flags & (uint8_t)MUT_GHOST)
        ops[nops++] = (uint8_t)MUT_GHOST;
    if ((eff_flags & (uint8_t)MUT_OCTAVE) && !(eff_flags & (uint8_t)MUT_DRUM))
        ops[nops++] = (uint8_t)MUT_OCTAVE;
    if (eff_flags & (uint8_t)MUT_DROP)
        ops[nops++] = (uint8_t)MUT_DROP;
    if (eff_flags & (uint8_t)MUT_VEL)
        ops[nops++] = (uint8_t)MUT_VEL;
    if (nops == 0u)
        return 0u;
    if (amount > len)
        amount = len;
    for (k = 0u; k < amount; k++) {
        uint8_t start = (uint8_t)(xorshift32(m) % nops), j;
        for (j = 0u; j < nops; j++) {
            uint8_t op = ops[(uint8_t)((start + j) % nops)];
            int ok = 0;
            if (op == (uint8_t)MUT_GHOST)
                ok = try_ghost(m, steps, len);
            else if (op == (uint8_t)MUT_OCTAVE)
                ok = try_octave(m, steps, len, lo, hi);
            else if (op == (uint8_t)MUT_DROP)
                ok = try_drop(m, steps, len);
            else if (op == (uint8_t)MUT_VEL)
                ok = try_vel(m, steps, len);
            if (ok) {
                applied++;
                break;
            }
        }
    }
    return applied;
}
