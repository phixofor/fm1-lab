/* Scenes: tiny (16 B RAM) Mute-Scenes & quantized scene launcher (scenes.h).
 * From fm1-lab modules/scenes (MIT, see its README). */
#include "scenes.h"

static void apply_scene(Scenes *s, uint8_t slot, uint8_t *out_mask)
{
    s->prev_mask = s->cur_mask;
    s->prev_active = s->active;
    s->has_prev = 1u;
    s->cur_mask = s->mask[slot];
    s->active = slot;
    s->queued = (uint8_t)SCENES_NONE;
    if (out_mask)
        *out_mask = s->cur_mask;
}

void scenes_init(Scenes *s)
{
    uint8_t i;
    if (!s)
        return;
    for (i = 0u; i < (uint8_t)SCENES_N; i++)
        s->mask[i] = 0u;
    s->used = 0u;
    s->active = (uint8_t)SCENES_NONE;
    s->queued = (uint8_t)SCENES_NONE;
    s->cur_mask = 0u;
    s->prev_mask = 0u;
    s->prev_active = (uint8_t)SCENES_NONE;
    s->has_prev = 0u;
    s->rsv = 0u;
}

int scenes_is_used(const Scenes *s, uint8_t slot)
{
    if (!s || slot >= (uint8_t)SCENES_N)
        return 0;
    return (s->used >> slot) & 1u ? 1 : 0;
}

int scenes_save(Scenes *s, uint8_t slot, uint8_t mute_mask)
{
    if (!s || slot >= (uint8_t)SCENES_N)
        return 0;
    s->mask[slot] = mute_mask;
    s->used = (uint8_t)(s->used | (uint8_t)(1u << slot));
    if (s->active == slot && s->cur_mask != mute_mask)
        s->active = (uint8_t)SCENES_NONE;
    return 1;
}

int scenes_clear(Scenes *s, uint8_t slot)
{
    if (!s || slot >= (uint8_t)SCENES_N)
        return 0;
    s->mask[slot] = 0u;
    s->used = (uint8_t)(s->used & (uint8_t)~(1u << slot));
    if (s->active == slot)
        s->active = (uint8_t)SCENES_NONE;
    if (s->queued == slot)
        s->queued = (uint8_t)SCENES_NONE;
    if (s->prev_active == slot)
        s->prev_active = (uint8_t)SCENES_NONE;
    return 1;
}

void scenes_set_live(Scenes *s, uint8_t mute_mask)
{
    if (!s)
        return;
    s->cur_mask = mute_mask;
    if (s->active < (uint8_t)SCENES_N && s->mask[s->active] != mute_mask)
        s->active = (uint8_t)SCENES_NONE;
}

int scenes_trigger(Scenes *s, uint8_t slot, int quantized, uint8_t *out_mask)
{
    if (!scenes_is_used(s, slot))
        return 0;
    if (quantized) {
        s->queued = slot;
        return 1;
    }
    apply_scene(s, slot, out_mask);
    return 1;
}

void scenes_cancel(Scenes *s)
{
    if (!s)
        return;
    s->queued = (uint8_t)SCENES_NONE;
}

int scenes_on_bar(Scenes *s, uint8_t *out_mask)
{
    uint8_t slot;
    if (!s || s->queued >= (uint8_t)SCENES_N)
        return 0;
    slot = s->queued;
    if (!scenes_is_used(s, slot)) {
        s->queued = (uint8_t)SCENES_NONE;
        return 0;
    }
    apply_scene(s, slot, out_mask);
    return 1;
}

int scenes_undo(Scenes *s, uint8_t *out_mask)
{
    if (!s || !s->has_prev)
        return 0;
    s->cur_mask = s->prev_mask;
    s->active = (s->prev_active < (uint8_t)SCENES_N && scenes_is_used(s, s->prev_active) &&
                 s->mask[s->prev_active] == s->prev_mask)
                    ? s->prev_active
                    : (uint8_t)SCENES_NONE;
    s->queued = (uint8_t)SCENES_NONE;
    s->has_prev = 0u;
    if (out_mask)
        *out_mask = s->cur_mask;
    return 1;
}
