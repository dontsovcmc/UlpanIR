/* Panasonic (Kaseikyo-family) 48-bit IR frame encoder: pure, hardware independent. Same duration format as nec.h.
 * Frame bytes on air, each MSB first: 0x40 0x04 (vendor), device, subdevice, function, device ^ subdevice ^ function.
 * Example: Panasonic Viera TV power = 40 04 01 00 BC BD (Tasmota docs, TX65FXW784; Flipper-IRDB N2QAYB* remotes carry
 * the same code bit-reversed). Timings (units 432 us): lead 8 on + 4 off, bit = 1 on + (1 off | 3 off), stop 1 on. */
#ifndef PANASONIC_H
#define PANASONIC_H
#include <stdint.h>
#include "nec.h"

/* address = (device << 8) | subdevice, function = command byte. Returns 0, or -1 on NULL output. */
int panasonic_encode(uint16_t address, uint8_t function, nec_frame_t *out);
/* The six bytes on air, in sending order. */
void panasonic_bytes(uint16_t address, uint8_t function, uint8_t out[6]);
#endif
