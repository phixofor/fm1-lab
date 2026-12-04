/* Morph: tiny (64 B RAM) Octatrack-style Scene A <-> Scene B parameter crossfader.
 * Bind up to 12 arbitrary parameters with Scene A and Scene B endpoints, then smoothly morph
 * all of them with a single 0..255 crossfader knob.
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/morph (MIT). */
#pragma once
#include <stdint.h>

#define MORPH_SLOTS 12u         /* 12 parameter slots (0..11) */

typedef struct Morph {
    int16_t a[MORPH_SLOTS];     /* 24 B: Scene A endpoint per slot */
    int16_t b[MORPH_SLOTS];     /* 24 B: Scene B endpoint per slot */
    uint8_t id[MORPH_SLOTS];    /* 12 B: caller-defined parameter ID per slot */
    uint16_t used;              /*  2 B: bitmask of active slots (bit i = slot i bound) */
    uint8_t pos;                /*  1 B: crossfader position (0 = pure A, 255 = pure B) */
    uint8_t rsv;                /*  1 B: reserved (0), keeps struct 64 B */
} Morph;

/* Reset all slots and set crossfader position to 0 (Scene A). Safe if m == NULL. */
void morph_init(Morph *m);

/* Bind slot (0..MORPH_SLOTS-1) to param_id with Scene A and Scene B endpoints.
 * Returns 1 on success, 0 if m == NULL or slot >= MORPH_SLOTS. */
int morph_bind(Morph *m, uint8_t slot, uint8_t param_id, int16_t val_a, int16_t val_b);

/* Unbind slot (0..MORPH_SLOTS-1). Returns 1 on success, 0 if m == NULL or slot >= MORPH_SLOTS. */
int morph_clear(Morph *m, uint8_t slot);

/* Returns 1 if slot is valid and bound, 0 otherwise. */
int morph_is_used(const Morph *m, uint8_t slot);

/* Set crossfader position (0 = Scene A, 255 = Scene B). Safe if m == NULL. */
void morph_set_pos(Morph *m, uint8_t pos);

/* Evaluate interpolated value for a bound slot at the current crossfader position.
 * Exact endpoints: pos == 0 returns val_a, pos == 255 returns val_b.
 * Writes *out_val if non-NULL. Returns 1 if slot is bound, 0 otherwise. */
int morph_eval(const Morph *m, uint8_t slot, int16_t *out_val);

/* Emit interpolated values for all bound slots in slot order (0..MORPH_SLOTS-1).
 * If emit == NULL, counts bound slots without calling back. Returns number of bound slots. */
uint8_t morph_apply_all(const Morph *m, void (*emit)(uint8_t param_id, int16_t val, void *ctx), void *ctx);

/* Swap Scene A and Scene B endpoints across all bound slots. Safe if m == NULL. */
void morph_swap(Morph *m);
