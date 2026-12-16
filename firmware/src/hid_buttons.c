#include "hid_buttons.h"
#include <string.h>

void hid_buttons_init(hid_buttons_t *h, const hid_buttons_cfg_t *cfg, uint32_t now_ms, bool a_down, bool b_down) {
    memset(h, 0, sizeof(*h));
    h->cfg = *cfg;
    h->raw_a = h->deb_a = a_down;
    h->raw_b = h->deb_b = b_down;
    h->changed_a = h->changed_b = now_ms;
    h->single_since = now_ms;
}

static void debounce(bool raw, bool *last_raw, bool *deb, uint32_t *changed, uint32_t now, uint8_t ms) {
    if (raw != *last_raw) {
        *last_raw = raw;
        *changed = now;
    }
    if (*last_raw != *deb && now - *changed >= ms) *deb = *last_raw;
}

hb_event_t hid_buttons_tick(hid_buttons_t *h, uint32_t now_ms, bool a_down, bool b_down) {
    debounce(a_down, &h->raw_a, &h->deb_a, &h->changed_a, now_ms, h->cfg.debounce_ms);
    debounce(b_down, &h->raw_b, &h->deb_b, &h->changed_b, now_ms, h->cfg.debounce_ms);

    if (h->deb_a && h->deb_b) {
        if (!h->both) {
            h->both = true;
            h->both_since = now_ms;
            h->wait_release = true;
        }
        if (h->cfg.config_hold_ms && now_ms - h->both_since >= h->cfg.config_hold_ms && h->both_since != UINT32_MAX) {
            h->both_since = UINT32_MAX; /* given once per hold */
            return HB_CONFIG;
        }
        return HB_NONE;
    }
    h->both = false;
    if (!h->deb_a && !h->deb_b) { /* released: a tap shorter than chord_ms counts now */
        hb_event_t tap = (!h->wait_release && !h->fired) ? h->single : HB_NONE;
        h->wait_release = false;
        h->single = HB_NONE;
        return tap;
    }
    if (h->wait_release) return HB_NONE;

    hb_event_t btn = h->deb_a ? HB_A : HB_B;
    if (btn != h->single) {
        h->single = btn;
        h->single_since = now_ms;
        h->fired = false;
    }
    if (!h->fired && now_ms - h->single_since >= h->cfg.chord_ms) {
        h->fired = true;
        return btn;
    }
    return HB_NONE;
}

bool hid_buttons_busy(const hid_buttons_t *h) {
    return h->raw_a || h->raw_b || h->deb_a || h->deb_b;
}
