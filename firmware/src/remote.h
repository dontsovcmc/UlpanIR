/* Button handling and frame scheduling: pure state machine, called every 1 ms.
 * Hardware independent; the caller reads buttons and performs the returned action. */
#ifndef REMOTE_H
#define REMOTE_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { BTN_NONE = 0, BTN_A, BTN_B } button_t;
typedef enum {
    ACT_NONE = 0,
    ACT_SEND_FRAME,
    ACT_SEND_REPEAT,
    ACT_STOP,   /* both buttons down while sending: abort the frame in progress */
    ACT_CONFIG, /* both buttons held config_hold_ms: enter the BLE config mode */
} action_kind_t;
/* ACT_SEND_FRAME: a new press. ACT_SEND_REPEAT: the next period while held, or a frame still owed after release
 * (min_frames); dispatch turns it into the protocol's repeat (docs/ir_protocols.md). */
typedef struct { action_kind_t kind; button_t button; } action_t;

typedef struct {
    uint16_t period_ms[2]; /* [0] = A, [1] = B: repeat period of the button's protocol */
    uint8_t min_frames[2]; /* frames sent even for a short press (Sony: 3) */
    uint8_t debounce_ms; /* level must be stable this long */
    uint16_t config_hold_ms; /* both buttons this long -> ACT_CONFIG; 0 disables */
} remote_cfg_t;

typedef struct {
    remote_cfg_t cfg;
    bool raw_a, raw_b, deb_a, deb_b;
    uint32_t changed_a, changed_b;
    button_t active;
    bool wait_release; /* sequence ended: ignore buttons until both are released */
    uint32_t last_start;
    uint8_t sent;       /* frames of the current press */
    bool both;          /* both buttons are down */
    bool config_sent;   /* ACT_CONFIG already given for this hold */
    uint32_t both_since;
} remote_t;

void remote_init(remote_t *r, const remote_cfg_t *cfg);
action_t remote_tick(remote_t *r, uint32_t now_ms, bool a_down, bool b_down);
#endif
