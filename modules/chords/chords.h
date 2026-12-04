/* Chords: tiny (12 B RAM) one-finger chord generator with voice leading and strum.
 * Pick a key, scale, and voicing style; press one key/degree -> outputs a 3- or 4-note chord
 * smoothly voice-led from the previous chord, sorted low-to-high with optional strum delays.
 * Portable C99, no libc, no malloc, nothing of any one firmware's. From fm1-lab modules/chords (MIT). */
#pragma once
#include <stdint.h>

#define CHORD_MAX_NOTES 4u

enum {
    CHORD_MAJ = 0,              /* Major (Ionian) */
    CHORD_MIN = 1,              /* Natural Minor (Aeolian) */
    CHORD_DOR = 2,              /* Dorian (house / lo-fi) */
    CHORD_SCALE_COUNT = 3
};

enum {
    CHORD_TRIAD   = 0,          /* 3-note diatonic triad (1-3-5) */
    CHORD_SEVENTH = 1,          /* 4-note diatonic 7th (1-3-5-7, lo-fi / house) */
    CHORD_SUS2    = 2,          /* 3-note ambient sus2 (1-2-5) */
    CHORD_POWER   = 3,          /* 3-note root + 5th + octave */
    CHORD_STYLE_COUNT = 4
};

typedef struct ChordOut {
    uint8_t note[CHORD_MAX_NOTES];  /* MIDI notes 0..127, sorted ascending */
    uint32_t delay[CHORD_MAX_NOTES];/* strum delay in ticks (0, strum, 2*strum, ...) */
    uint8_t n;                      /* number of notes (0..CHORD_MAX_NOTES) */
    uint8_t rsv[3];
} ChordOut;

typedef struct Chords {
    uint8_t root_pc;            /* key root pitch class 0..11 (C..B) */
    uint8_t scale;              /* CHORD_MAJ / CHORD_MIN / CHORD_DOR */
    uint8_t style;              /* CHORD_TRIAD / CHORD_SEVENTH / CHORD_SUS2 / CHORD_POWER */
    uint8_t has_prev;           /* 1 if prev[] holds a valid previous chord */
    uint8_t prev[CHORD_MAX_NOTES];
    uint8_t prev_n;
    uint8_t rsv[3];
} Chords;

/* Initialize with key root (wraps mod 12), scale, and style (invalid scale/style fall back to 0).
 * Safe if c == NULL. */
void chords_init(Chords *c, uint8_t root_pc, uint8_t scale, uint8_t style);

/* Reset voice-leading memory (next chord starts fresh in base_oct). Safe if c == NULL. */
void chords_reset_vl(Chords *c);

/* Build a chord for diatonic scale degree (0..6, wraps mod 7) in base_oct (e.g. 4 -> C4=60).
 * Clamps/voice-leads notes into lo..hi (0..127, lo <= hi).
 * Writes sorted notes and strum delays into 'out'. Returns number of notes (0 on invalid args). */
uint8_t chords_build(Chords *c, uint8_t degree, uint8_t base_oct, uint8_t lo, uint8_t hi,
                     uint32_t strum_ticks, ChordOut *out);
