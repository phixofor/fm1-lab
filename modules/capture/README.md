# Capture

Keep what was played without REC, and turn it into a take afterwards, like Ableton Note's Capture. Portable C99:
no libc, no malloc, no firmware of its own. MIT ([LICENSE](../../LICENSE)). Idea and status: [#1](https://github.com/phixofor/fm1-lab/issues/1).

| File | What |
| --- | --- |
| `capture.h`, `capture.c` | the module: a ring of note events and the functions that take notes back out |
| `test_capture.c` | its tests: `cc -std=c99 -Wall -Wextra test_capture.c capture.c && ./a.out` |

**Used in:**
- [phixofor/jiant](https://github.com/phixofor/jiant), branch `capture`: `firmware/src/seq_capture.c` (a step sequencer: notes go
  into steps, held ones as TIEs).
- [phixofor/h1](https://github.com/phixofor/h1), branch `capture`: the "Capture" section of `core/synth.c` (a free-time looper).
Copy the two files into your firmware. Change them here first, then copy again.

## What it does, and what you do

The module only remembers notes and hands them back, whole and in order. **What a take becomes is yours to
write:** a new loop, a layer, a pattern, a MIDI file. That code is your firmware's own (in h1, about 150 lines).

## Use it in five steps

### 1. Keep a ring

```c
#include "capture.h"
static Cap cap;                      /* CAP_N events: 256 by default, 12 bytes each (3 KB) */
```

Change `CAP_N` in `capture.h` to trade RAM for memory: 256 events are 128 notes.

### 2. Keep a clock

Ticks that rise with the tempo and never stop, also when nothing plays. Musical ticks (not samples), so a phrase
keeps its bars when the tempo changes. h1 counts 96 to a quarter note:

```c
static uint32_t cap_ticks;
static float cap_frac;

void every_audio_block(float ticks_this_block)
{
    uint32_t whole;
    cap_frac += ticks_this_block;
    whole = (uint32_t)cap_frac;
    cap_ticks += whole;
    cap_frac -= (float)whole;
}
```

### 3. Feed it every live note that is not being recorded

```c
void on_live_note(int note, int on, int vel)
{
    if (recording)                   /* REC keeps those itself: don't take them twice */
        return;
    cap_put(&cap, cap_ticks, note, on, vel, current_sound,
            loop_playing ? loop_position_in_ticks : -1);
}
```

- `part` is yours: whatever says which sound played the note (h1: instrument and algorithm).
- `pos` is where the loop was, 0 to 65534 ticks, or `-1` with no loop playing.
- Feed it where notes enter the synth (keys and MIDI in), not the loop's own playback.

Empty the ring when the firmware starts or loads a saved state: `cap_clear(&cap);`. Notes kept from before a load can
point at sounds that are no longer set up (in h1 this crashed; the fuzzer found it).

### 4. Take

Two passes over the same notes: first count them (to check there is room), then write them. `cap_take` hands each
event to your function, in order of time. Every note-on gets its note-off: one still held ends at `now`.

**A new loop from the last phrase** (what came after a silence):

```c
typedef struct { int count; uint32_t t0, tn; } Span;

static void measure(const CapEv *e, void *p)
{
    Span *s = p;
    if (e->on && !s->count++)
        s->t0 = e->t;                /* the phrase's first note-on */
    s->tn = e->t;                    /* its last event */
}

static uint32_t t0;
static void write_new(const CapEv *e, void *p)
{
    uint32_t len = *(uint32_t *)p, tick = e->t - t0;
    if (tick >= len)
        tick = len - 1;              /* a note-off on the loop's very end: just inside it */
    your_loop_add(tick, e->note, e->on, e->vel, e->part);
}

int capture_new_loop(uint32_t bar_ticks)
{
    uint32_t now = cap_ticks, from, len;
    Span s = {0, 0, 0};
    if (!cap_phrase(&cap, 2 * bar_ticks, &from))                  /* a phrase after 2 bars of silence */
        return 0;                                                 /* nothing played */
    cap_take(&cap, from, now, -1, 0, measure, &s);
    if (!s.count || !your_loop_has_room(2 * s.count))
        return 0;
    len = cap_loop_len(s.tn - s.t0, bar_ticks, 128);              /* 1, 2, 4 ... 128 bars */
    t0 = s.t0;
    cap_take(&cap, from, now, -1, 0, write_new, &len);
    cap_consume(&cap);                                            /* never taken twice */
    your_loop_start(len);
    return 1;
}
```

**A layer over the loop playing** (what was played along over its last pass, where it was heard):

```c
static void write_layer(const CapEv *e, void *p)
{
    (void)p;
    your_loop_add(e->pos, e->note, e->on, e->vel, e->part);     /* e->pos: where the loop was */
}

int capture_layer(uint32_t loop_len, int loop_pos)
{
    uint32_t now = cap_ticks, from = now > loop_len ? now - loop_len : 0;
    Span s = {0, 0, 0};
    cap_take(&cap, from, now, loop_pos, 1, measure, &s);         /* need_pos = 1: only notes played over the loop */
    if (!s.count || !your_loop_has_room(2 * s.count))
        return 0;
    cap_take(&cap, from, now, loop_pos, 1, write_layer, 0);
    cap_consume(&cap);
    return 1;
}
```

### 5. Mind the threads

The ring is not locked. Call `cap_put` and `cap_take` from the same thread (h1: the audio thread, with the take
posted to it as an event), or guard them yourself.

## Limits

- **No tempo detection.** Free playing is rounded up to whole bars, doubled: a 3.3-bar phrase becomes a 4-bar loop
  with a gap at the end.
- **The ring forgets.** Past `CAP_N` events the oldest go. A note whose note-on is gone is left out whole.
- **Room is yours to check.** Count first (step 4), write second: the module never writes into your loop.
- **Not tested on a device.** Host tests only, here and in h1 (with ASan/UBSan and h1's fuzzer).
