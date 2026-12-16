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

static hb_event_t up_of(hb_event_t b) { return b == HB_A ? HB_A_UP : b == HB_B ? HB_B_UP : HB_NONE; }

/* The button that gave its event is no longer the one down: its release, once. */
static hb_event_t release_fired(hid_buttons_t *h) {
    hb_event_t up = h->fired ? up_of(h->single) : HB_NONE;
    h->fired = false;
    return up;
}

hb_event_t hid_buttons_tick(hid_buttons_t *h, uint32_t now_ms, bool a_down, bool b_down) {
    debounce(a_down, &h->raw_a, &h->deb_a, &h->changed_a, now_ms, h->cfg.debounce_ms);
    debounce(b_down, &h->raw_b, &h->deb_b, &h->changed_b, now_ms, h->cfg.debounce_ms);
    if (h->up_pending != HB_NONE) {
        hb_event_t up = h->up_pending;
        h->up_pending = HB_NONE;
        return up;
    }

    if (h->deb_a && h->deb_b) {
        if (!h->both) {
            h->both = true;
            h->both_since = now_ms;
            h->wait_release = true;
            hb_event_t up = release_fired(h);
            if (up != HB_NONE) return up;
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
        hb_event_t up = release_fired(h);
        h->wait_release = false;
        h->single = HB_NONE;
        if (tap != HB_NONE) h->up_pending = up_of(tap);
        return tap != HB_NONE ? tap : up;
    }
    if (h->wait_release) return HB_NONE;

    hb_event_t btn = h->deb_a ? HB_A : HB_B;
    if (btn != h->single) { /* one button let go and the other pressed within one debounce */
        hb_event_t up = release_fired(h);
        h->single = btn;
        h->single_since = now_ms;
        if (up != HB_NONE) return up;
    }
    if (!h->fired && now_ms - h->single_since >= h->cfg.chord_ms) {
        h->fired = true;
        return btn;
    }
    return HB_NONE;
}

bool hid_buttons_busy(const hid_buttons_t *h) {
    return h->raw_a || h->raw_b || h->deb_a || h->deb_b || h->up_pending != HB_NONE;
}
