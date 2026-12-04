# Morph (Octatrack-style Scene A ↔ Scene B Crossfader)

Bind up to 12 arbitrary synth/FX parameters with Scene A and Scene B endpoints, then smoothly morph all of them at once with a single 0..255 crossfader knob.

- **RAM:** `sizeof(Morph) == 64` bytes (Structure of Arrays, zero padding, zero static state, zero heap).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include <stddef.h>
#include "morph.h"

Morph mo;
morph_init(&mo);

/* Bind filter cutoff (id 1) and reverb send (id 2) */
morph_bind(&mo, 0, 1, 200, 1000);
morph_bind(&mo, 1, 2, 0, 90);

/* Sweep crossfader to 50% and apply to synth parameters */
morph_set_pos(&mo, 128);
morph_apply_all(&mo, apply_param_cb, NULL);
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_morph.c morph.c -o test_morph && ./test_morph
```
