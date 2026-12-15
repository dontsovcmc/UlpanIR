/* A button code -> the frame on air, for every protocol of ir_protocols.h (docs/ir_protocols.md).
 * Field layout is Flipper Zero's: address and command are the numbers of a Flipper-IRDB file. */
#ifndef IR_ENCODE_H
#define IR_ENCODE_H
#include <stdbool.h>
#include "ir_frame.h"
#include "settings.h"

/* Full frame. toggle: the RC5/RC6 toggle bit (ignored by other protocols). Returns 0, or -1 on a bad code. */
int ir_encode(const button_code_t *code, bool toggle, ir_frame_t *out);
/* Repeat code of a HOLD_REPEAT_CODE protocol (NEC family, Samsung32); -1 for any other protocol. */
int ir_encode_repeat(const button_code_t *code, ir_frame_t *out);
#endif
