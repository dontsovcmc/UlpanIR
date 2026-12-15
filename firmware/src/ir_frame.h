/* One IR frame: carrier + durations, alternating mark (carrier on) and space, starting with a mark.
 * Units: half-microseconds (562.5 us = 1125). Pure, hardware independent. */
#ifndef IR_FRAME_H
#define IR_FRAME_H
#include <stdbool.h>
#include <stdint.h>

#define IR_FRAME_MAX 100 /* longest: Kaseikyo, lead 2 + 48 bits x 2 + stop 1 = 99 */

typedef struct {
    uint32_t carrier_hz;
    uint16_t half_us[IR_FRAME_MAX];
    uint8_t count;
    bool overflow; /* a duration did not fit: the frame must not be sent */
} ir_frame_t;

void ir_frame_begin(ir_frame_t *f, uint32_t carrier_hz);
/* Appends a mark or a space; joins it with the previous duration of the same level (Manchester codes);
 * a space before the first mark is dropped (leading silence). */
void ir_frame_add(ir_frame_t *f, bool mark, uint32_t half_us);
/* Drops a trailing space: a frame ends with a mark. Returns 0, or -1 on overflow or an empty frame. */
int ir_frame_end(ir_frame_t *f);
#endif
