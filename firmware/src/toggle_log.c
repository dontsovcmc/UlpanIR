#include "toggle_log.h"

uint16_t toggle_log_count(bool (*used)(uint16_t i, void *ctx), void *ctx) {
    uint16_t lo = 0, hi = TOGGLE_LOG_WORDS; /* answer in [lo, hi] */
    while (lo < hi) {
        uint16_t mid = (uint16_t)((lo + hi) / 2);
        if (used(mid, ctx)) lo = (uint16_t)(mid + 1);
        else hi = mid;
    }
    return lo;
}
