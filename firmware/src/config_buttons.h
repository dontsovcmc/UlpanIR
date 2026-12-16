/* Buttons in the BLE configuration mode (add-remote-config, «Кнопки в режиме настройки»).
 * Pure logic on top of remote.c and dispatch.c, called every few ms:
 *  - IR mode: a press sends the button's code as in normal work (repeats while held, double flash without a code);
 *  - Bluetooth mode: a press only flashes the indicator once, no IR (no host link in the config mode);
 *  - every new press is reported, so the page can show it;
 *  - both buttons held config_hold_ms switch the remote off.
 * The buttons still held from entering the mode are ignored until both are released. */
#ifndef CONFIG_BUTTONS_H
#define CONFIG_BUTTONS_H
#include "dispatch.h"

typedef struct {
    remote_t remote;
    bool armed; /* both buttons were released after entering the mode */
} cfg_buttons_t;

typedef struct {
    bool off;        /* both buttons held: switch the remote off */
    bool stop;       /* the second button came while sending: stop the frame */
    button_t press;  /* a new press of this button (BTN_NONE: none) */
    out_t out;       /* what to send: frame, repeat or a flash without IR */
} cfg_event_t;

void cfg_buttons_init(cfg_buttons_t *c, uint8_t debounce_ms, uint16_t off_hold_ms);
/* s: the current settings (the page may change them meanwhile). */
cfg_event_t cfg_buttons_tick(cfg_buttons_t *c, const settings_t *s, uint32_t now_ms, bool a_down, bool b_down);
#endif
