/* Mutate: tiny (8 B RAM) one-button musical loop variation generator (Ableton Note / Move style).
 * Applies light, musical variations (ghost hits, octave shifts, late-bar drops, velocity nudges)
 * in-place on a step buffer. Pairs with 1-step undo.
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/mutate (MIT). */
#pragma once
#include <stdint.h>

#define MUT_MAX_STEPS 64u

/* Bitflags for mutate_apply() */
#define MUT_GHOST   (1u << 0)   /* add soft ghost note on an empty step */
#define MUT_OCTAVE  (1u << 1)   /* shift an active melodic note by +/-12 semitones */
#define MUT_DROP    (1u << 2)   /* mute an active step (prefers last quarter; never empties loop) */
#define MUT_VEL     (1u << 3)   /* nudge an active step's velocity by +/-10..24 */
#define MUT_DRUM    (1u << 4)   /* drum track: suppresses MUT_OCTAVE */
#define MUT_ALL     (MUT_GHOST | MUT_OCTAVE | MUT_DROP | MUT_VEL)

typedef struct MutStep {
    uint8_t active;             /* 0 = rest, non-zero = note/hit active */
    uint8_t note;               /* MIDI note 0..127 */
    uint8_t vel;                /* velocity 1..127 */
    uint8_t rsv;                /* reserved (0) */
} MutStep;

typedef struct Mutate {
    uint32_t rng;               /* xorshift32 PRNG state */
    uint8_t rsv[4];             /* reserved (0), keeps struct 8 B */
} Mutate;

/* Reset and seed the PRNG (seed 0 uses a non-zero default). Safe if m == NULL. */
void mutate_init(Mutate *m, uint32_t seed);

/* Apply up to 'amount' (1..len) musical mutations in-place on steps[0..len-1].
 *   len:    number of steps (1..MUT_MAX_STEPS)
 *   amount: target number of edits (1..len)
 *   flags:  bitmask of MUT_* operations (0 defaults to MUT_ALL)
 *   lo, hi: allowed MIDI note range for MUT_OCTAVE (0..127, lo <= hi)
 * Returns the number of mutations actually applied (0 if inputs are invalid or loop is empty). */
uint8_t mutate_apply(Mutate *m, MutStep *steps, uint8_t len, uint8_t amount,
                     uint8_t flags, uint8_t lo, uint8_t hi);
