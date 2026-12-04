/* Morph: tiny (64 B RAM) Octatrack-style Scene A <-> Scene B parameter crossfader (morph.h).
 * From fm1-lab modules/morph (MIT, see its README). */
#include "morph.h"

static int16_t lerp_i16(int16_t a, int16_t b, uint8_t pos)
{
    int32_t diff, num;
    if (pos == 0u)
        return a;
    if (pos == 255u)
        return b;
    diff = (int32_t)b - (int32_t)a;             /* -65535..+65535 */
    num = diff * (int32_t)pos;                  /* fits comfortably in int32_t */
    if (num >= 0)
        num += 127;
    else
        num -= 127;
    return (int16_t)((int32_t)a + (num / 255));
}

void morph_init(Morph *m)
{
    uint8_t i;
    if (!m)
        return;
    for (i = 0u; i < (uint8_t)MORPH_SLOTS; i++) {
        m->a[i] = 0;
        m->b[i] = 0;
        m->id[i] = 0u;
    }
    m->used = 0u;
    m->pos = 0u;
    m->rsv = 0u;
}

int morph_is_used(const Morph *m, uint8_t slot)
{
    if (!m || slot >= (uint8_t)MORPH_SLOTS)
        return 0;
    return (((unsigned)m->used >> slot) & 1u) ? 1 : 0;
}

int morph_bind(Morph *m, uint8_t slot, uint8_t param_id, int16_t val_a, int16_t val_b)
{
    if (!m || slot >= (uint8_t)MORPH_SLOTS)
        return 0;
    m->id[slot] = param_id;
    m->a[slot] = val_a;
    m->b[slot] = val_b;
    m->used = (uint16_t)(m->used | (uint16_t)(1u << slot));
    return 1;
}

int morph_clear(Morph *m, uint8_t slot)
{
    if (!m || slot >= (uint8_t)MORPH_SLOTS)
        return 0;
    m->a[slot] = 0;
    m->b[slot] = 0;
    m->id[slot] = 0u;
    m->used = (uint16_t)(m->used & (uint16_t)~(1u << slot));
    return 1;
}

void morph_set_pos(Morph *m, uint8_t pos)
{
    if (!m)
        return;
    m->pos = pos;
}

int morph_eval(const Morph *m, uint8_t slot, int16_t *out_val)
{
    if (!morph_is_used(m, slot))
        return 0;
    if (out_val)
        *out_val = lerp_i16(m->a[slot], m->b[slot], m->pos);
    return 1;
}

uint8_t morph_apply_all(const Morph *m, void (*emit)(uint8_t param_id, int16_t val, void *ctx), void *ctx)
{
    uint8_t i, count = 0u;
    if (!m)
        return 0u;
    for (i = 0u; i < (uint8_t)MORPH_SLOTS; i++) {
        if (!(((unsigned)m->used >> i) & 1u))
            continue;
        if (emit)
            emit(m->id[i], lerp_i16(m->a[i], m->b[i], m->pos), ctx);
        count++;
    }
    return count;
}

void morph_swap(Morph *m)
{
    uint8_t i;
    if (!m)
        return;
    for (i = 0u; i < (uint8_t)MORPH_SLOTS; i++) {
        if (((unsigned)m->used >> i) & 1u) {
            int16_t tmp = m->a[i];
            m->a[i] = m->b[i];
            m->b[i] = tmp;
        }
    }
}
