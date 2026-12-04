# Mutate (Auto-Variation)

One-button musical loop variation generator (Ableton Note / Move style). Applies light, musical edits in-place on a step buffer — ghost hits, ±1 octave shifts, late-bar drops (keeping step 0 anchored and never emptying the loop), and velocity nudges — so you can keep a 1-bar loop alive without manual arranging. Pairs naturally with 1-step undo.

- **RAM:** `sizeof(Mutate) == 8` bytes (zero static state, zero heap).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include "mutate.h"

Mutate mut;
MutStep steps[16] = {0};

mutate_init(&mut, 12345u);
steps[0] = (MutStep){1, 60, 100, 0};
steps[4] = (MutStep){1, 64, 96, 0};
steps[8] = (MutStep){1, 67, 100, 0};
steps[12] = (MutStep){1, 72, 92, 0};

/* Apply 2 light variations within MIDI notes 36..84 */
mutate_apply(&mut, steps, 16, 2, MUT_ALL, 36, 84);
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_mutate.c mutate.c -o test_mutate && ./test_mutate
```
