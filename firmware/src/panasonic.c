#include "panasonic.h"
#include <stddef.h>

/* half-microseconds: 432 us = 864 */
#define UNIT 864
#define LEAD_MARK (8 * UNIT)  /* 3456 us */
#define LEAD_SPACE (4 * UNIT) /* 1728 us */
#define ZERO_SPACE UNIT       /* 432 us */
#define ONE_SPACE (3 * UNIT)  /* 1296 us */

void panasonic_bytes(uint16_t address, uint8_t function, uint8_t out[6]) {
    uint8_t dev = (uint8_t)(address >> 8), sub = (uint8_t)address;
    out[0] = 0x40;
    out[1] = 0x04;
    out[2] = dev;
    out[3] = sub;
    out[4] = function;
    out[5] = (uint8_t)(dev ^ sub ^ function);
}

int panasonic_encode(uint16_t address, uint8_t function, nec_frame_t *out) {
    if (out == NULL) return -1;
    uint8_t b[6];
    panasonic_bytes(address, function, b);
    uint8_t n = 0;
    out->half_us[n++] = LEAD_MARK;
    out->half_us[n++] = LEAD_SPACE;
    for (int k = 0; k < 48; k++) {
        out->half_us[n++] = UNIT;
        out->half_us[n++] = ((b[k / 8] >> (7 - k % 8)) & 1) ? ONE_SPACE : ZERO_SPACE;
    }
    out->half_us[n++] = UNIT;
    out->count = n;
    return 0;
}
