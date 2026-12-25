#ifndef RNG_H
#define RNG_H

#include <stdint.h>

// Deterministic generator shared by every random rule in the engine. The same
// seed produces the same game on every platform, which libc rand() does not.
void rng_seed(uint64_t seed);

// Uniform integer in [0, bound). Returns 0 when bound is 0.
uint32_t rng_below(uint32_t bound);

#endif
