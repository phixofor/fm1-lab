/* Scenes: tiny (16 B RAM) Mute-Scenes & quantized scene launcher, so you can perform song arrangements
 * with one button per section (Ableton Note / Move style) without programming a timeline.
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/scenes (MIT). */
#pragma once
#include <stdint.h>

#define SCENES_N    8u          /* 8 scene slots (0..7) */
#define SCENES_NONE 0xFFu       /* sentinel for no active / no queued scene */

typedef struct Scenes {
    uint8_t mask[SCENES_N];     /* 8 B: track mute bitmask per scene (bit i = track i muted) */
    uint8_t used;               /* 1 B: bitmask of populated scenes (bit s = slot s saved) */
    uint8_t active;             /* 1 B: active scene (0..7) or SCENES_NONE */
    uint8_t queued;             /* 1 B: queued scene for next bar (0..7) or SCENES_NONE */
    uint8_t cur_mask;           /* 1 B: current live track mute bitmask */
    uint8_t prev_mask;          /* 1 B: previous mute bitmask for 1-step undo */
    uint8_t prev_active;        /* 1 B: previous active scene for 1-step undo */
    uint8_t has_prev;           /* 1 B: 1 if undo snapshot is valid */
    uint8_t rsv;                /* 1 B: reserved (0) */
} Scenes;

/* Reset all scenes and state. Safe if s == NULL. */
void scenes_init(Scenes *s);

/* Save a track mute bitmask into slot (0..SCENES_N-1). Returns 1 on success, 0 if invalid. */
int scenes_save(Scenes *s, uint8_t slot, uint8_t mute_mask);

/* Clear a scene slot. If it was active or queued, clears that state. Returns 1 on success, 0 if invalid. */
int scenes_clear(Scenes *s, uint8_t slot);

/* Returns 1 if slot is valid and populated, 0 otherwise. */
int scenes_is_used(const Scenes *s, uint8_t slot);

/* Keep live mute bitmask in sync when the user manually toggles a track mute.
 * If mute_mask differs from the active scene, active becomes SCENES_NONE. */
void scenes_set_live(Scenes *s, uint8_t mute_mask);

/* Trigger a saved scene slot:
 *   quantized != 0: queues slot for the next bar boundary (returns 1 if queued, 0 if invalid/empty).
 *   quantized == 0: switches immediately, saves 1-step undo, writes *out_mask if non-NULL (returns 1). */
int scenes_trigger(Scenes *s, uint8_t slot, int quantized, uint8_t *out_mask);

/* Cancel any pending quantized scene switch. */
void scenes_cancel(Scenes *s);

/* Call at each bar boundary. If a scene is queued (and still populated), switches to it,
 * saves 1-step undo, writes *out_mask if non-NULL, and returns 1. Otherwise returns 0. */
int scenes_on_bar(Scenes *s, uint8_t *out_mask);

/* 1-step undo of the last scene switch. Cancels any queued scene, restores previous mask/active,
 * writes *out_mask if non-NULL, and returns 1. Returns 0 if no undo snapshot is available. */
int scenes_undo(Scenes *s, uint8_t *out_mask);
