#include "hid_session.h"
#include "config.h"
#include <string.h>

void hid_session_start(hid_session_t *s, uint32_t now_ms) {
    memset(s, 0, sizeof(*s));
    s->state = HS_SEARCH;
    s->start = now_ms;
}

static hb_event_t sent(hid_session_t *s, uint32_t now_ms, hb_event_t button) {
    s->last_sent = now_ms;
    s->sent_any = true;
    return button;
}

hb_event_t hid_session_press(hid_session_t *s, uint32_t now_ms, hb_event_t button) {
    if (button != HB_A && button != HB_B) return HB_NONE;
    if (s->state == HS_LINKED) {
        s->last_press = now_ms;
        return sent(s, now_ms, button);
    }
    if (s->state == HS_SEARCH && s->pending == HB_NONE) { /* the press that woke the remote waits for the link */
        s->pending = button;
        s->pending_at = now_ms;
    }
    return HB_NONE; /* other presses without a link are dropped */
}

hb_event_t hid_session_linked(hid_session_t *s, uint32_t now_ms) {
    if (s->state != HS_SEARCH) return HB_NONE;
    s->state = HS_LINKED;
    s->last_press = now_ms;
    hb_event_t p = s->pending;
    s->pending = HB_NONE;
    if (p != HB_NONE && now_ms - s->pending_at <= HID_FIRST_PRESS_MS) return sent(s, now_ms, p);
    return HB_NONE;
}

void hid_session_disconnected(hid_session_t *s) {
    if (s->state == HS_LINKED) s->state = HS_OFF; /* a link that never got encrypted: keep searching */
}

hs_state_t hid_session_tick(hid_session_t *s, uint32_t now_ms) {
    if (s->state == HS_SEARCH && now_ms - s->start >= HID_SEARCH_MS) s->state = HS_OFF;
    if (s->state == HS_LINKED && now_ms - s->last_press >= HID_IDLE_MS) s->state = HS_OFF;
    return s->state;
}

bool hid_session_led(const hid_session_t *s, uint32_t now_ms) {
    if (s->state == HS_SEARCH) return (now_ms - s->start) % HID_BLINK_PERIOD_MS < HID_BLINK_ON_MS;
    if (s->state == HS_LINKED) return s->sent_any && now_ms - s->last_sent < HID_FLASH_MS;
    return false;
}
