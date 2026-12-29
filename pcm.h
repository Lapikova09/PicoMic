#pragma once
#include <stdint.h>
static inline int16_t pcm(uint32_t word) {
    int32_t v = (int32_t)(word & 0xffffff00u) >> 14;
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
}
