#include "ir_out.h"
#include "config.h"
#include "ir_encode.h"
#include "ir_frame.h"
#include "ir_tx.h"
#include "log.h"
#include "toggle_store.h"

static ir_frame_t frame;
static bool toggle; /* RC5/RC6 toggle bit of the current press */

/* Indicator only, no IR: an LED-only frame, the LED stays on for the whole frame (a duration must fit 16 bits of
 * half-microseconds, so long flashes are built of several parts). */
static void led_frame(uint32_t on1_half_us, uint32_t gap_half_us, uint32_t on2_half_us) {
    ir_frame_begin(&frame, IR_CARRIER_HZ);
    ir_frame_add(&frame, true, on1_half_us);
    ir_frame_add(&frame, false, gap_half_us); /* still lit: the LED follows the frame, not its marks */
    ir_frame_add(&frame, true, on2_half_us);
    ir_frame_end(&frame);
}

/* Button without a code: «blink-blink» — 80 ms on, 120 ms off, 80 ms on — and no IR.
 * A frame of 25 + 30 + 25 ms sent twice with a 200 ms period. */
#define NOCODE_PERIOD_MS 200
static void flash_no_code(void) {
    led_frame(50000u, 60000u, 50000u);
    ir_tx_start_repeated(&frame, false, 2, NOCODE_PERIOD_MS);
}

/* Bluetooth mode in the config mode: one flash of HID_FLASH_MS (20 + 10 + 20 ms), as a key that reached the host. */
static void flash_once(void) {
    led_frame(HID_FLASH_MS * 800u, HID_FLASH_MS * 400u, HID_FLASH_MS * 800u);
    ir_tx_start(&frame, false);
}

bool ir_out_send(const out_t *o) {
    int err;
    if (o->kind == OUT_UNASSIGNED) {
        flash_no_code();
        return true;
    }
    if (o->kind == OUT_FLASH) {
        flash_once();
        return true;
    }
    if (o->kind == OUT_REPEAT) {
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
    ir_tx_start(&frame, true);
    return true;
}
