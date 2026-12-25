#include "rng.h"

static uint64_t rng_state;

void rng_seed(uint64_t seed) {
    rng_state = seed;
}

// splitmix64
static uint64_t rng_next(void) {
    uint64_t z = (rng_state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

uint32_t rng_below(uint32_t bound) {
    if (bound == 0) return 0;
    return (uint32_t)(((rng_next() >> 32) * bound) >> 32);
}
