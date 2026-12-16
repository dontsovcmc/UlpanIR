#include "config_buttons.h"
#include <string.h>

void cfg_buttons_init(cfg_buttons_t *c, uint8_t debounce_ms, uint16_t off_hold_ms) {
    remote_cfg_t cfg = {.debounce_ms = debounce_ms, .config_hold_ms = off_hold_ms};
    memset(c, 0, sizeof(*c));
    remote_init(&c->remote, &cfg);
}

cfg_event_t cfg_buttons_tick(cfg_buttons_t *c, const settings_t *s, uint32_t now_ms, bool a_down, bool b_down) {
    cfg_event_t ev = {false, false, BTN_NONE, {OUT_NONE, {0}, false}};
    if (!c->armed) {
        if (a_down || b_down) return ev; /* still held from the entering gesture */
        c->armed = true;
    }
    dispatch_remote_cfg(s, &c->remote.cfg); /* periods follow codes saved from the page meanwhile */
    action_t a = remote_tick(&c->remote, now_ms, a_down, b_down);
    if (a.kind == ACT_CONFIG) ev.off = true;
    if (a.kind == ACT_STOP) ev.stop = true;
    if (a.kind == ACT_SEND_FRAME) ev.press = a.button;
    if (s->mode == MODE_BLE) {
        if (a.kind == ACT_SEND_FRAME) ev.out.kind = OUT_UNASSIGNED; /* one flash per press, no IR, no repeats */
    } else {
        ev.out = dispatch_action(s, a);
    }
    return ev;
}
