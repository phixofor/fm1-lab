# Takelink

Compact binary + Base64URL encoder/decoder for sharing a captured take as a short URL. Portable C99: no libc,
no malloc, no firmware of its own. MIT ([LICENSE](../../LICENSE)). Idea: [#17](https://github.com/phixofor/fm1-lab/issues/17).

| File | What |
| --- | --- |
| `takelink.h`, `takelink.c` | the module: delta-time varint + running-part + Base64URL codec |
| `test_takelink.c` | its tests: `cc -std=c99 -Wall -Wextra test_takelink.c takelink.c && ./a.out` |

## Usage

```c
#include "takelink.h"

char token[256];
size_t len = tlink_encode(120, 96, events, n_events, token, sizeof token);
/* https://.../?t=<token> */

uint16_t bpm, tpqn;
if (tlink_decode(token, len, 0, 0, 0, 0) >= 0)   /* optional whole-token validation pass */
    tlink_decode(token, len, &bpm, &tpqn, my_emit, ctx);
```
