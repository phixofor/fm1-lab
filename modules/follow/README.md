# Follow (Auto-Follow Bass / Harmony Link)

Link a bass, arp, or lead track to follow the active chord track's harmony in real time — play a chord progression with one finger (`modules/chords`) and the follower track stays in key automatically.

- **RAM:** `sizeof(Follow) == 12` bytes (zero static state, zero heap).
- **Modes:** `FOLLOW_ROOT` (shortest-delta transposition), `FOLLOW_FIFTH` (snap to root/fifth), `FOLLOW_CHORD` (snap to nearest chord tone).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include "follow.h"

Follow flw;
uint8_t chord[3] = {65, 69, 72}; /* F major */

follow_init(&flw, 0, FOLLOW_ROOT);   /* bass pattern written in C */
follow_set_chord(&flw, chord, 3);    /* active chord changed to F major */

uint8_t bass = follow_map(&flw, 48, 36, 72); /* C3 -> F3 (53) */
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_follow.c follow.c -o test_follow && ./test_follow
```
