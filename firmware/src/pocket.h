/* Pocket firmware (docs/superpowers/specs/2026-12-20-pocket-firmware-design.md): fixed codes, no Bluetooth.
 * A button held too long (in a bag) or both buttons -> stop IR and sleep. Pure logic, called every 1 ms. */
#ifndef POCKET_H
#define POCKET_H
#include <stdbool.h>
#include <stdint.h>
#include "settings.h"

/* Build arguments (make APP=pocket CODE_A_PROTO=... , firmware/README.md); defaults: Optoma classic series,
 * A = power on/off, B = AV mute (web/devices.js, CLASSIC). */
#ifndef POCKET_STUCK_MS
#define POCKET_STUCK_MS 3000
#endif
#ifndef POCKET_A_PROTOCOL
#define POCKET_A_PROTOCOL IRP_NEC
#endif
#ifndef POCKET_A_ADDRESS
#define POCKET_A_ADDRESS 0x32
#endif
#ifndef POCKET_A_COMMAND
#define POCKET_A_COMMAND 0x81
#endif
#ifndef POCKET_B_PROTOCOL
#define POCKET_B_PROTOCOL IRP_NEC
#endif
#ifndef POCKET_B_ADDRESS
#define POCKET_B_ADDRESS 0x32
#endif
#ifndef POCKET_B_COMMAND
#define POCKET_B_COMMAND 0x8A
#endif

typedef struct {
    uint8_t debounce_ms;
    uint16_t stuck_ms;
    bool held;          /* a hold is going on: some button down, no release of debounce_ms since */
    uint32_t held_since;
    uint32_t up_since;  /* both up since (valid while held and both up) */
    bool up;
    bool both;
    uint32_t both_since;
} pocket_t;

void pocket_init(pocket_t *p, uint8_t debounce_ms, uint16_t stuck_ms);
/* Raw button levels; true = sleep now (a hold of stuck_ms, or both buttons down for debounce_ms). */
bool pocket_tick(pocket_t *p, uint32_t now_ms, bool a_down, bool b_down);
/* IR mode with the built-in codes. NULL if they pass the settings checks; otherwise the reason, and both buttons are
 * left without a code (a press gives the double flash, no IR). */
const char *pocket_settings(settings_t *s);
#endif
