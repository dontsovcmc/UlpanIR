/* Session of the Bluetooth mode (openspec add-ble-hid-modes, design.md decision 4): pure state machine, no stack.
 * Search (advertising) -> linked (connected and encrypted) -> off. The caller feeds button events, link events and
 * time, sends the keys it returns and switches off when the state becomes HS_OFF. Times: config.h. */
#ifndef HID_SESSION_H
#define HID_SESSION_H
#include <stdbool.h>
#include <stdint.h>
#include "hid_buttons.h"

typedef enum { HS_SEARCH = 0, HS_LINKED, HS_OFF } hs_state_t;

typedef struct {
    hs_state_t state;
    uint32_t start;      /* woke up */
    uint32_t last_press; /* linked: last button press */
    uint32_t last_sent;  /* last key sent, for the indicator flash */
    bool sent_any;
    hb_event_t pending;  /* searching: the press that woke the remote */
    uint32_t pending_at;
} hid_session_t;

void hid_session_start(hid_session_t *s, uint32_t now_ms);
/* A button press (HB_A / HB_B); returns the button whose key to send now, or HB_NONE. */
hb_event_t hid_session_press(hid_session_t *s, uint32_t now_ms, hb_event_t button);
/* Connected and encrypted; returns the woken press to send now, or HB_NONE. */
hb_event_t hid_session_linked(hid_session_t *s, uint32_t now_ms);
/* The host disconnected. */
void hid_session_disconnected(hid_session_t *s);
/* Time passes; returns the state (HS_OFF: switch the remote off). */
hs_state_t hid_session_tick(hid_session_t *s, uint32_t now_ms);
/* Indicator: searching blinks 0.1 s of every 1 s; linked dark, a short flash after each key sent. */
bool hid_session_led(const hid_session_t *s, uint32_t now_ms);
#endif
