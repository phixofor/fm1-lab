/* Host unit tests for modules/euclid. Build & run:
 *   cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror -fsanitize=address,undefined test_euclid.c euclid.c && ./a.out */
#include <stdio.h>
#include "euclid.h"

static int checks, fails;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } \
} while (0)

static int popcount64(uint64_t x)
{
    int n = 0;
    while (x) {
        n += (int)(x & 1u);
        x >>= 1;
    }
    return n;
}

int main(void)
{
    Euclid e;
    uint64_t m;

    CHECK(sizeof(Euclid) == 16u, "sizeof(Euclid) == 16 bytes");

    /* Invalid / boundary guards */
    CHECK(euclid_mask(0, 3, 0) == 0u, "steps == 0 returns 0");
    CHECK(euclid_mask(EUCLID_MAX_STEPS + 1u, 3, 0) == 0u, "steps > 64 returns 0");
    CHECK(euclid_mask(8, 0, 0) == 0u, "pulses == 0 returns 0");
    CHECK(!euclid_set(NULL, 8, 3, 0), "euclid_set rejects NULL");
    CHECK(!euclid_set(&e, 0, 3, 0), "euclid_set rejects steps == 0");
    CHECK(!euclid_hit(NULL, 0), "euclid_hit rejects NULL");

    /* Classic Cuban tresillo: E(3,8) = hits at 0, 3, 6 -> 0b01001001 = 0x49 */
    m = euclid_mask(8, 3, 0);
    CHECK(m == 0x49u, "E(3,8) is tresillo (steps 0, 3, 6)");

    /* Rotation by 1: hits at 1, 4, 7 -> 0b10010010 = 0x92 */
    m = euclid_mask(8, 3, 1);
    CHECK(m == 0x92u, "E(3,8, rot=1) shifts to steps 1, 4, 7");

    /* Four-on-the-floor: E(4,16) = hits at 0, 4, 8, 12 -> 0x1111 */
    m = euclid_mask(16, 4, 0);
    CHECK(m == 0x1111u, "E(4,16) is 0, 4, 8, 12");

    /* Pulses clamped to steps (all 64 bits set for E(64, 99)) */
    m = euclid_mask(64, 99, 0);
    CHECK(m == UINT64_MAX, "E(64, 99) clamps to all 64 bits set");

    /* euclid_set + euclid_hit wrapping */
    CHECK(euclid_set(&e, 8, 5, 0) && popcount64(e.mask) == 5, "E(5,8) has 5 hits");
    CHECK(euclid_hit(&e, 0) == 1 && euclid_hit(&e, 8) == 1, "euclid_hit wraps mod steps");

    printf("euclid: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
