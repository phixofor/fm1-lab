/* Follow: tiny (12 B RAM) Auto-Follow Bass / Harmony Link between tracks.
 * Tracks the active chord's pitch classes and transposes or snaps a follower track's notes
 * (bassline, arp, lead) into the current harmony in real time.
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/follow (MIT). */
#pragma once
#include <stdint.h>

#define FOLLOW_MAX_PCS 4u

enum {
    FOLLOW_ROOT  = 0,           /* transpose pattern by shortest delta from ref_root to chord root */
    FOLLOW_FIFTH = 1,           /* snap notes to nearest chord root or fifth */
    FOLLOW_CHORD = 2,           /* snap notes to nearest active chord tone */
    FOLLOW_MODE_COUNT = 3
};

typedef struct Follow {
    uint8_t chord_pc[FOLLOW_MAX_PCS]; /* 4 B: active chord pitch classes 0..11 (chord_pc[0] = root) */
    uint8_t chord_n;                  /* 1 B: number of active chord pitch classes (0..4) */
    uint8_t ref_root;                 /* 1 B: pattern's reference root pitch class (0..11) */
    uint8_t mode;                     /* 1 B: FOLLOW_ROOT / FOLLOW_FIFTH / FOLLOW_CHORD */
    uint8_t rsv[5];                   /* 5 B: reserved (0), keeps struct 12 B */
} Follow;

/* Initialize with pattern reference root (wraps mod 12) and mode (invalid mode falls back to FOLLOW_ROOT).
 * Safe if f == NULL. */
void follow_init(Follow *f, uint8_t ref_root_pc, uint8_t mode);

/* Update active chord from MIDI notes[0..n-1] (notes[0] sets the chord root).
 * Deduplicates pitch classes up to FOLLOW_MAX_PCS. Safe if f == NULL or notes == NULL. */
void follow_set_chord(Follow *f, const uint8_t *notes, uint8_t n);

/* Clear active chord (follow_map passes notes through unchanged). Safe if f == NULL. */
void follow_clear_chord(Follow *f);

/* Map a pattern MIDI note (masked to 0..127) into lo..hi (0..127, lo <= hi) using the active chord.
 * If f == NULL, no chord is active, or lo..hi is invalid, returns note & 127 (clamped if lo..hi is valid). */
uint8_t follow_map(const Follow *f, uint8_t note, uint8_t lo, uint8_t hi);
