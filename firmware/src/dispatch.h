/* What to output for a button action given the stored settings (add-remote-config, docs/ir_protocols.md).
 * Pure logic: the caller sends the frame, the repeat code or, for a button without a code, a double flash of
 * the indicator with no IR — once per press, nothing while the button is held. */
#ifndef DISPATCH_H
#define DISPATCH_H
#include "remote.h"
#include "settings.h"

/* OUT_FLASH: one indicator flash, no IR (a press in the config mode of the Bluetooth mode, config_buttons.c). */
typedef enum { OUT_NONE = 0, OUT_FRAME, OUT_REPEAT, OUT_UNASSIGNED, OUT_FLASH } out_kind_t;
typedef struct {
    out_kind_t kind;
    button_code_t code; /* OUT_FRAME, OUT_REPEAT: the button's code */
    bool new_press;     /* OUT_FRAME of a new press: RC5/RC6 flip the toggle bit */
} out_t;

/* Repeat period and minimum frames of each button from its protocol (a button without a code: the defaults). */
void dispatch_remote_cfg(const settings_t *s, remote_cfg_t *cfg);
out_t dispatch_action(const settings_t *s, action_t a);
#endif
