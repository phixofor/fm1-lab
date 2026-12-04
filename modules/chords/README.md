# Chords (One-Finger Chords with Voice Leading & Strum)

Press one key/degree to play 3- or 4-note diatonic chords (`TRIAD`, `SEVENTH`, `SUS2`, `POWER`) in Major, Natural Minor, or Dorian, with automatic voice leading from the previous chord and optional strum delays.

- **RAM:** `sizeof(Chords) == 12` bytes (zero static state, zero heap).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include "chords.h"

Chords ch;
ChordOut out;

chords_init(&ch, 2, CHORD_DOR, CHORD_SEVENTH); /* D Dorian 7th chords */
chords_build(&ch, 0, 4, 36, 84, 8u, &out);     /* i7 with 8-tick strum */
chords_build(&ch, 3, 4, 36, 84, 8u, &out);     /* IV7 voice-led smoothly */
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_chords.c chords.c -o test_chords && ./test_chords
```
