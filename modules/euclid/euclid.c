/* Euclid: tiny (16 B RAM) Euclidean rhythm generator (euclid.h).
 * From fm1-lab modules/euclid (MIT, see its README). */
#include "euclid.h"

uint64_t euclid_mask(uint8_t steps, uint8_t pulses, uint8_t rot)
{
    uint64_t mask = 0u;
    uint8_t i, r;
    if (steps == 0u || steps > (uint8_t)EUCLID_MAX_STEPS || pulses == 0u)
        return 0u;
    if (pulses > steps)
        pulses = steps;
    r = (uint8_t)(rot % steps);
    for (i = 0u; i < steps; i++) {
        if (((uint32_t)i * (uint32_t)pulses) % (uint32_t)steps < (uint32_t)pulses) {
            uint8_t dst = (uint8_t)(((uint32_t)i + (uint32_t)r) % (uint32_t)steps);
            mask |= (uint64_t)1u << dst;
        }
    }
    return mask;
}

int euclid_set(Euclid *e, uint8_t steps, uint8_t pulses, uint8_t rot)
{
    if (!e || steps == 0u || steps > (uint8_t)EUCLID_MAX_STEPS)
        return 0;
    if (pulses > steps)
        pulses = steps;
    e->steps = steps;
    e->pulses = pulses;
    e->rot = (uint8_t)(rot % steps);
    e->mask = euclid_mask(steps, pulses, e->rot);
    e->rsv[0] = e->rsv[1] = e->rsv[2] = e->rsv[3] = e->rsv[4] = 0u;
    return 1;
}

int euclid_hit(const Euclid *e, uint32_t step)
{
    uint32_t idx;
    if (!e || e->steps == 0u || e->steps > (uint8_t)EUCLID_MAX_STEPS)
        return 0;
    idx = step % (uint32_t)e->steps;
    return (e->mask >> idx) & (uint64_t)1u ? 1 : 0;
}
