#include "ir_out.h"
#include "ir_encode.h"
#include "ir_tx.h"
#include "log.h"
#include "toggle_store.h"

static ir_frame_t frame;
static bool toggle; /* RC5/RC6 toggle bit of the current press */

bool ir_out_send(const out_t *o) {
    int err;
    if (o->kind == OUT_UNASSIGNED) {
        button_code_t none = {true, IRP_NEC, 0, 0};
        err = ir_encode(&none, false, &frame); /* only the duration of a full frame is used */
    } else if (o->kind == OUT_REPEAT) {
        err = ir_encode_repeat(&o->code, &frame);
    } else {
        if (o->new_press && ir_protocol(o->code.protocol)->hold == HOLD_TOGGLE) toggle = toggle_next();
        err = ir_encode(&o->code, toggle, &frame);
    }
    if (err) {
        LOG("frame not built: %s 0x%lX/0x%X", ir_protocol(o->code.protocol)->name, (unsigned long)o->code.address,
            o->code.command);
        return false;
    }
    ir_tx_start(&frame, o->kind != OUT_UNASSIGNED); /* no code: indicator flash, no IR */
    return true;
}
