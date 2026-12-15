/* RC5/RC6 toggle bit that survives power-off (the power latch cuts the RAM): a log in its own 4 KB DataFlash
 * block, one 4-byte word written per new press, erased only when full. Toggle of a press = words written, mod 2.
 * 1024 presses per erase: the flash lives far longer than the battery. Pure logic, the store is a callback. */
#ifndef TOGGLE_LOG_H
#define TOGGLE_LOG_H
#include <stdbool.h>
#include <stdint.h>

#define TOGGLE_LOG_WORDS 1024 /* 4 KB / 4 */

/* used(i): word i is written. Written words always form a prefix; binary search, 11 reads. */
uint16_t toggle_log_count(bool (*used)(uint16_t i, void *ctx), void *ctx);
#endif
