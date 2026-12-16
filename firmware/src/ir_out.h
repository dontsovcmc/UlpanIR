/* Sends what dispatch decided: the button's IR frame, its repeat code, or the indicator flash without IR.
 * Used by the normal mode (main.c) and the config mode (ble_config.c). */
#ifndef IR_OUT_H
#define IR_OUT_H
#include "dispatch.h"

/* The caller checks ir_tx_busy() first. Returns false if the frame could not be built. */
bool ir_out_send(const out_t *o);
#endif
