#include "dispatch.h"

static void button_cfg(const button_code_t *c, uint16_t *period_ms, uint8_t *min_frames) {
    const ir_protocol_info_t *p = c->assigned ? ir_protocol(c->protocol) : 0;
    *period_ms = p ? p->period_ms : IR_PERIOD_DEFAULT_MS;
    *min_frames = p ? p->min_frames : 1;
}

void dispatch_remote_cfg(const settings_t *s, remote_cfg_t *cfg) {
    button_cfg(&s->a, &cfg->period_ms[0], &cfg->min_frames[0]);
    button_cfg(&s->b, &cfg->period_ms[1], &cfg->min_frames[1]);
}

out_t dispatch_action(const settings_t *s, action_t a) {
    out_t o = {OUT_NONE, {0}, false};
    if ((a.kind != ACT_SEND_FRAME && a.kind != ACT_SEND_REPEAT) || a.button == BTN_NONE) return o;
    const button_code_t *code = (a.button == BTN_A) ? &s->a : &s->b;
    if (!code->assigned) { /* no IR: a double flash once per press, nothing while held (owner, 16.12.2026) */
        if (a.kind == ACT_SEND_FRAME) o.kind = OUT_UNASSIGNED;
        return o;
    }
    const ir_protocol_info_t *p = ir_protocol(code->protocol);
    if (!p) return o;
    o.code = *code;
    o.new_press = a.kind == ACT_SEND_FRAME;
    o.kind = (a.kind == ACT_SEND_REPEAT && p->hold == HOLD_REPEAT_CODE) ? OUT_REPEAT : OUT_FRAME;
    return o;
}
