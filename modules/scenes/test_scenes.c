/* Host unit tests for modules/scenes. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_scenes.c scenes.c && ./a.out */
#include <stdio.h>
#include "scenes.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

int main(void)
{
    Scenes s;
    uint8_t out = 0xAAu;

    /* 1. Compactness & init */
    CHECK(sizeof(Scenes) == 16u, "sizeof(Scenes) == 16 bytes");
    scenes_init(&s);
    CHECK(s.used == 0u && s.active == SCENES_NONE && s.queued == SCENES_NONE && !s.has_prev,
          "init zeroes state");

    /* 2. NULL and out-of-range guards */
    scenes_init(NULL);
    scenes_cancel(NULL);
    scenes_set_live(NULL, 0x0Fu);
    CHECK(!scenes_save(NULL, 0, 1) && !scenes_save(&s, SCENES_N, 1), "save rejects NULL / OOB");
    CHECK(!scenes_clear(NULL, 0) && !scenes_clear(&s, SCENES_N), "clear rejects NULL / OOB");
    CHECK(!scenes_is_used(NULL, 0) && !scenes_is_used(&s, SCENES_N), "is_used rejects NULL / OOB");
    CHECK(!scenes_trigger(NULL, 0, 0, &out) && !scenes_trigger(&s, 0, 0, &out),
          "trigger rejects NULL / empty slot");
    CHECK(!scenes_on_bar(NULL, &out) && !scenes_on_bar(&s, &out), "on_bar rejects NULL / nothing queued");
    CHECK(!scenes_undo(NULL, &out) && !scenes_undo(&s, &out), "undo rejects NULL / no history");

    /* 3. Save & immediate trigger */
    CHECK(scenes_save(&s, 0, 0x3Eu) && scenes_is_used(&s, 0), "save slot 0");
    CHECK(scenes_save(&s, 2, 0x00u) && scenes_is_used(&s, 2), "save slot 2");
    scenes_set_live(&s, 0x3Fu);
    CHECK(scenes_trigger(&s, 0, 0, &out) && out == 0x3Eu && s.active == 0u && s.cur_mask == 0x3Eu,
          "immediate trigger switches and writes out_mask");
    CHECK(scenes_trigger(&s, 2, 0, NULL) && s.active == 2u && s.cur_mask == 0x00u,
          "immediate trigger allows NULL out_mask");

    /* 4. Quantized trigger + on_bar + cancel */
    CHECK(scenes_trigger(&s, 0, 1, &out) && s.queued == 0u && s.active == 2u,
          "quantized trigger queues without switching yet");
    scenes_cancel(&s);
    CHECK(s.queued == SCENES_NONE && !scenes_on_bar(&s, &out), "cancel clears queued scene");

    CHECK(scenes_trigger(&s, 0, 1, NULL) && s.queued == 0u, "re-queue slot 0");
    CHECK(scenes_on_bar(&s, &out) && out == 0x3Eu && s.active == 0u && s.queued == SCENES_NONE,
          "on_bar applies queued scene");
    CHECK(!scenes_on_bar(&s, &out), "second on_bar is a no-op");

    /* 5. Manual live mute diverges from active scene */
    scenes_set_live(&s, 0x1Eu);
    CHECK(s.cur_mask == 0x1Eu && s.active == SCENES_NONE,
          "manual mute clears active when diverging");

    /* 6. 1-step undo */
    CHECK(scenes_trigger(&s, 2, 0, &out) && out == 0x00u && s.active == 2u, "switch to slot 2");
    CHECK(scenes_trigger(&s, 0, 1, NULL) && s.queued == 0u, "queue slot 0 before undo");
    CHECK(scenes_undo(&s, &out) && out == 0x1Eu && s.active == SCENES_NONE && s.queued == SCENES_NONE,
          "undo restores prev_mask and cancels queue");
    CHECK(!scenes_undo(&s, &out), "undo is strictly 1-step");

    /* 6b. Undo after overwriting prev_active slot restores prev_mask but clears active */
    CHECK(scenes_trigger(&s, 0, 0, NULL) && s.active == 0u, "activate slot 0");
    CHECK(scenes_trigger(&s, 2, 0, NULL) && s.active == 2u, "switch to slot 2");
    CHECK(scenes_save(&s, 0, 0x04u), "overwrite slot 0 before undo");
    CHECK(scenes_undo(&s, &out) && out == 0x3Eu && s.active == SCENES_NONE,
          "undo restores historical mask and clears stale active");
    CHECK(scenes_save(&s, 0, 0x3Eu), "restore slot 0");

    /* 7. Clearing active / queued slots */
    CHECK(scenes_trigger(&s, 0, 0, NULL) && s.active == 0u, "activate slot 0");
    CHECK(scenes_trigger(&s, 2, 1, NULL) && s.queued == 2u, "queue slot 2");
    CHECK(scenes_clear(&s, 2) && !scenes_is_used(&s, 2) && s.queued == SCENES_NONE,
          "clearing queued slot cancels queue");
    CHECK(scenes_clear(&s, 0) && !scenes_is_used(&s, 0) && s.active == SCENES_NONE,
          "clearing active slot clears active");

    printf("scenes: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
