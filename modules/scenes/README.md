# Scenes (Mute-Scenes & Quantized Scene Launch)

Perform song arrangements with one button per section (Ableton Note / Move style) without programming a timeline. Save up to 8 track mute bitmasks as scenes, queue the next scene with a single press, and switch cleanly on the next bar boundary — with 1-step undo.

- **RAM:** `sizeof(Scenes) == 16` bytes (zero static state, zero heap).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include <stddef.h>
#include "scenes.h"

Scenes sc;
uint8_t mute_mask = 0;

scenes_init(&sc);
scenes_save(&sc, 0, 0x3Eu); /* Scene 0: only Track 0 unmuted (intro) */
scenes_save(&sc, 1, 0x3Cu); /* Scene 1: Tracks 0+1 unmuted (verse) */
scenes_save(&sc, 2, 0x00u); /* Scene 2: all tracks unmuted (drop) */

/* Queue Scene 2 to launch on the next bar */
scenes_trigger(&sc, 2, 1, NULL);

/* In your sequencer's bar-boundary handler: */
if (scenes_on_bar(&sc, &mute_mask)) {
    apply_track_mutes(mute_mask);
}

/* Oops — revert to the previous mute state: */
if (scenes_undo(&sc, &mute_mask)) {
    apply_track_mutes(mute_mask);
}
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_scenes.c scenes.c -o test_scenes && ./test_scenes
```
