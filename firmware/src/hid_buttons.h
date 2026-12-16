/* Buttons in the Bluetooth mode (openspec add-ble-hid-modes, design.md decision 3): pure logic, no hardware.
 * One press gives one event, however long the button is held. Both buttons give no key: held config_hold_ms they
 * ask for the config mode. A single button counts after chord_ms without the other one (or on release, for a shorter
 * tap), so pressing both together never sends a key first. Called on every button interrupt and every 20 ms while a button is down.
 * A button that gave HB_A / HB_B gives HB_A_UP / HB_B_UP once when it is released, or when the other button joins it
 * (a key held while the button is down must never stick). */
#ifndef HID_BUTTONS_H
#define HID_BUTTONS_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { HB_NONE = 0, HB_A, HB_B, HB_CONFIG, HB_A_UP, HB_B_UP } hb_event_t;

typedef struct {
    uint8_t debounce_ms;
    uint16_t chord_ms;
    uint16_t config_hold_ms;
} hid_buttons_cfg_t;

typedef struct {
    hid_buttons_cfg_t cfg;
    bool raw_a, raw_b, deb_a, deb_b;
    uint32_t changed_a, changed_b;
    hb_event_t single;     /* the one button down now (HB_A / HB_B), HB_NONE otherwise */
    uint32_t single_since;
    bool fired;            /* event already given for this press */
    bool both;             /* both buttons down */
    uint32_t both_since;
    bool wait_release;     /* after both: nothing until all buttons are released */
    hb_event_t up_pending; /* a tap: its release, given on the next tick */
} hid_buttons_t;

/* a_down, b_down: buttons at start. The press that powered the remote is already debounced (the power latch). */
void hid_buttons_init(hid_buttons_t *h, const hid_buttons_cfg_t *cfg, uint32_t now_ms, bool a_down, bool b_down);
hb_event_t hid_buttons_tick(hid_buttons_t *h, uint32_t now_ms, bool a_down, bool b_down);
/* A button is down or still bouncing: keep calling hid_buttons_tick every few ms. */
bool hid_buttons_busy(const hid_buttons_t *h);
#endif
