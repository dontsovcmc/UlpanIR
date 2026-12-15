#include "ir_frame.h"
#include <string.h>

void ir_frame_begin(ir_frame_t *f, uint32_t carrier_hz) {
    memset(f, 0, sizeof(*f));
    f->carrier_hz = carrier_hz;
}

void ir_frame_add(ir_frame_t *f, bool mark, uint32_t half_us) {
    if (half_us == 0) return;
    if (f->count == 0 && !mark) return;
    bool last_is_mark = (f->count & 1) != 0; /* odd count: the last duration is a mark */
    if (f->count && last_is_mark == mark) {
        uint32_t sum = f->half_us[f->count - 1] + half_us;
        if (sum > UINT16_MAX) f->overflow = true;
        else f->half_us[f->count - 1] = (uint16_t)sum;
        return;
    }
    if (f->count >= IR_FRAME_MAX || half_us > UINT16_MAX) {
        f->overflow = true;
        return;
    }
    f->half_us[f->count++] = (uint16_t)half_us;
}

int ir_frame_end(ir_frame_t *f) {
    if (f->count && (f->count & 1) == 0) f->count--;
    return (f->overflow || f->count == 0) ? -1 : 0;
}
