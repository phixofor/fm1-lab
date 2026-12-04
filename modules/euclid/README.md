# Euclid (Euclidean Rhythm Generator)

Distributes `pulses` hits as evenly as possible across `steps` (`1..64`) with optional rotation — generating classic tresillo, cinquillo, breakbeat, and techno grooves with two knobs and zero step programming.

- **RAM:** `sizeof(Euclid) == 16` bytes (zero static state, zero heap, O(1) hit lookup).
- **Portability:** Pure C99, no `libc`, no `malloc`, firmware-agnostic.
- **License:** MIT.

## Usage

```c
#include "euclid.h"

Euclid e;
euclid_set(&e, 16, 5, 0); /* 5 hits over 16 steps */

for (uint32_t step = 0; step < 16; step++) {
    if (euclid_hit(&e, step)) {
        trigger_drum();
    }
}
```

## Host Tests

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_euclid.c euclid.c -o test_euclid && ./test_euclid
```
