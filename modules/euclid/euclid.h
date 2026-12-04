/* Euclid: tiny (16 B RAM) Euclidean rhythm generator (1..64 steps, pulses, rotation).
 * Distributes 'pulses' hits as evenly as possible across 'steps' (with step 0 anchored when rot == 0).
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/euclid (MIT). */
#pragma once
#include <stdint.h>

#define EUCLID_MAX_STEPS 64u

typedef struct Euclid {
    uint64_t mask;              /* 8 B: bit i == 1 means step i is a hit */
    uint8_t steps;              /* 1..EUCLID_MAX_STEPS */
    uint8_t pulses;             /* 0..steps */
    uint8_t rot;                /* rotation offset (0..steps-1) */
    uint8_t rsv[5];             /* reserved (0), keeps struct 16 B */
} Euclid;

/* Compute a 64-bit Euclidean rhythm bitmask (bit i = step i, 0 <= i < steps).
 * Returns 0 if steps == 0, steps > EUCLID_MAX_STEPS, or pulses == 0.
 * If pulses > steps, pulses is clamped to steps. */
uint64_t euclid_mask(uint8_t steps, uint8_t pulses, uint8_t rot);

/* Configure a Euclid state and precompute its bitmask. Returns 1 on success, 0 on invalid args. */
int euclid_set(Euclid *e, uint8_t steps, uint8_t pulses, uint8_t rot);

/* Returns 1 if 'step' (wrapped mod e->steps) is a hit, 0 otherwise.
 * Safe if e == NULL or zero-initialized; callers must zero-initialize e or call euclid_set() first. */
int euclid_hit(const Euclid *e, uint32_t step);
