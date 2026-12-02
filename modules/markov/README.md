# Markov

A tiny (~240 B RAM) 1st-order Markov model of your note transitions and timing, so the synth can answer your phrases
in your own style (call & response). Portable C99: no libc, no malloc, no firmware of its own. MIT ([LICENSE](../../LICENSE)).
Idea: [#26](https://github.com/phixofor/fm1-lab/issues/26).

| File | What |
| --- | --- |
| `markov.h`, `markov.c` | the module: pitch-class & quantized-IOI transition tables (~240 B) |
| `test_markov.c` | its tests: `cc -std=c99 -Wall -Wextra test_markov.c markov.c && ./a.out` |

## Why it fits in ~240 bytes

A naive `128 × 128` MIDI note matrix would take 16 KB. Instead, `Markov` tracks:
- **12 × 12 pitch-class transitions** (`uint8_t`, 144 B) — stays in your key/scale and picks the nearest octave within your played range.
- **8 × 8 quantized rhythm (IOI) transitions** (`uint8_t`, 64 B) — tempo-independent subdivisions of a beat (1/16 to whole note).
- **Automatic aging**: when a count hits 255, the row halves so the model keeps adapting to what you play now.

## Usage

```c
#include "markov.h"
static Markov mk;

markov_init(&mk, 12345);
/* Feed every live note-on (or events from cap_take) */
markov_feed(&mk, tick, beat_ticks, note, vel);
/* Ask for a 4-note reply starting from your last note */
markov_reply(&mk, last_note, beat_ticks, 4, my_emit, ctx);
```
