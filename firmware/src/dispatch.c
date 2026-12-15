#include "dispatch.h"

uint16_t dispatch_period_ms(uint8_t repeat_hz) {
    if (repeat_hz == 0) repeat_hz = 1; /* settings_parse never lets 0 through; guard anyway */
    return (uint16_t)((1000u + repeat_hz / 2u) / repeat_hz);
}

out_t dispatch_action(const settings_t *s, action_t a) {
    out_t o = {OUT_NONE, {0}};
    if (a.kind == ACT_NONE || a.button == BTN_NONE) return o;
    const button_code_t *code = (a.button == BTN_A) ? &s->a : &s->b;
    if (!code->assigned) {
        o.kind = OUT_UNASSIGNED; /* no IR; the indicator flashes as for a frame (owner, 27.11.2026) */
        return o;
    }
    if (code->protocol == IRP_KASEIKYO && (a.repeat || a.kind == ACT_SEND_REPEAT)) {
        return o; /* Panasonic power is a toggle: one frame per press, holding must not flip the TV again and again */
    }
    if (a.kind == ACT_SEND_REPEAT) {
        o.kind = OUT_REPEAT;
    } else {
        o.kind = OUT_FRAME;
        o.code = *code;
    }
    return o;
}
