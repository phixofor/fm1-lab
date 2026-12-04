/* Host unit tests for modules/morph. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_morph.c morph.c && ./a.out */
#include <stdio.h>
#include "morph.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

typedef struct {
    uint8_t ids[MORPH_SLOTS];
    int16_t vals[MORPH_SLOTS];
    uint8_t n;
} Log;

static void log_cb(uint8_t param_id, int16_t val, void *ctx)
{
    Log *l = (Log *)ctx;
    if (l->n < MORPH_SLOTS) {
        l->ids[l->n] = param_id;
        l->vals[l->n] = val;
        l->n++;
    }
}

int main(void)
{
    Morph m;
    int16_t v = 0;
    Log log;

    /* 1. Compactness & init */
    CHECK(sizeof(Morph) == 64u, "sizeof(Morph) == 64 bytes");
    morph_init(NULL);
    morph_set_pos(NULL, 128);
    morph_swap(NULL);
    morph_init(&m);
    CHECK(m.used == 0u && m.pos == 0u, "init zeroes state");

    /* 2. NULL / OOB guards */
    CHECK(!morph_bind(NULL, 0, 1, 0, 100) && !morph_bind(&m, MORPH_SLOTS, 1, 0, 100),
          "bind rejects NULL / OOB");
    CHECK(!morph_clear(NULL, 0) && !morph_clear(&m, MORPH_SLOTS), "clear rejects NULL / OOB");
    CHECK(!morph_is_used(NULL, 0) && !morph_is_used(&m, MORPH_SLOTS), "is_used rejects NULL / OOB");
    CHECK(!morph_eval(NULL, 0, &v) && !morph_eval(&m, 0, &v), "eval rejects NULL / unbound");
    CHECK(morph_apply_all(NULL, log_cb, &log) == 0u, "apply_all rejects NULL");

    /* 3. Exact endpoints & midpoint */
    CHECK(morph_bind(&m, 0, 10, 0, 1000) && morph_is_used(&m, 0), "bind slot 0");
    CHECK(morph_bind(&m, 1, 20, 100, -100) && morph_is_used(&m, 1), "bind slot 1 (descending)");
    CHECK(morph_bind(&m, 2, 30, INT16_MIN, INT16_MAX), "bind slot 2 (full int16 range)");

    morph_set_pos(&m, 0);
    CHECK(morph_eval(&m, 0, &v) && v == 0, "pos=0 exact A (slot 0)");
    CHECK(morph_eval(&m, 2, &v) && v == INT16_MIN, "pos=0 exact INT16_MIN");

    morph_set_pos(&m, 255);
    CHECK(morph_eval(&m, 0, &v) && v == 1000, "pos=255 exact B (slot 0)");
    CHECK(morph_eval(&m, 1, &v) && v == -100, "pos=255 exact B (slot 1)");
    CHECK(morph_eval(&m, 2, &v) && v == INT16_MAX, "pos=255 exact INT16_MAX");

    morph_set_pos(&m, 128);
    CHECK(morph_eval(&m, 0, &v) && v == 502, "pos=128 rounds 1000*128/255 = 502");
    CHECK(morph_eval(&m, 1, &v) && v == 0, "pos=128 descending midpoint = 0");
    CHECK(morph_eval(&m, 2, &v) && v == 128, "pos=128 full int16 range without overflow");
    CHECK(morph_eval(&m, 0, NULL), "eval allows NULL out_val");

    /* 4. apply_all + NULL emit */
    log.n = 0u;
    CHECK(morph_apply_all(&m, log_cb, &log) == 3u && log.n == 3u, "apply_all emits 3 bound slots");
    CHECK(log.ids[0] == 10u && log.vals[0] == 502 && log.ids[1] == 20u && log.vals[1] == 0,
          "apply_all delivers id and value in slot order");
    CHECK(morph_apply_all(&m, NULL, NULL) == 3u, "apply_all counts slots with NULL emit");

    /* 5. swap & clear */
    morph_set_pos(&m, 0);
    morph_swap(&m);
    CHECK(morph_eval(&m, 0, &v) && v == 1000, "swap flips A and B");
    CHECK(morph_clear(&m, 1) && !morph_is_used(&m, 1) && morph_apply_all(&m, NULL, NULL) == 2u,
          "clear unbinds slot 1");

    printf("morph: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
