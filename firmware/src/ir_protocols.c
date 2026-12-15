#include "ir_protocols.h"
#include <stddef.h>

/* Sources (docs/ir_protocols.md): Flipper Zero lib/infrared (facts only), RC5 4096 / 36 kHz = 113.8 ms,
 * RC6 106.7 ms (Philips), Samsung32 46 ms after the frame and 97 ms between repeats (Flipper) = ~108 ms,
 * Kaseikyo carrier 36.7 kHz (IRP {37k,432}; Flipper sends 38 kHz). RCA, Pioneer: no period -> default. */
static const ir_protocol_info_t TABLE[IRP_COUNT] = {
    [IRP_NEC] = {"NEC", 38000, 8, 8, HOLD_REPEAT_CODE, 110, 1},
    [IRP_NECEXT] = {"NECext", 38000, 16, 16, HOLD_REPEAT_CODE, 110, 1},
    [IRP_NEC42] = {"NEC42", 38000, 13, 8, HOLD_REPEAT_CODE, 110, 1},
    [IRP_NEC42EXT] = {"NEC42ext", 38000, 26, 16, HOLD_REPEAT_CODE, 110, 1},
    [IRP_SAMSUNG32] = {"Samsung32", 38000, 8, 8, HOLD_REPEAT_CODE, 108, 1},
    [IRP_RC6] = {"RC6", 36000, 8, 8, HOLD_TOGGLE, 107, 1},
    [IRP_RC5] = {"RC5", 36000, 5, 6, HOLD_TOGGLE, 114, 1},
    [IRP_RC5X] = {"RC5X", 36000, 5, 7, HOLD_TOGGLE, 114, 1},
    [IRP_SIRC] = {"SIRC", 40000, 5, 7, HOLD_FULL_FRAME, 45, 3},
    [IRP_SIRC15] = {"SIRC15", 40000, 8, 7, HOLD_FULL_FRAME, 45, 3},
    [IRP_SIRC20] = {"SIRC20", 40000, 13, 7, HOLD_FULL_FRAME, 45, 3},
    [IRP_KASEIKYO] = {"Kaseikyo", 36700, 26, 10, HOLD_FULL_FRAME, 130, 1},
    [IRP_RCA] = {"RCA", 38000, 4, 8, HOLD_FULL_FRAME, IR_PERIOD_DEFAULT_MS, 1},
    [IRP_PIONEER] = {"Pioneer", 40000, 8, 8, HOLD_FULL_FRAME, IR_PERIOD_DEFAULT_MS, 2},
};

const ir_protocol_info_t *ir_protocol(unsigned p) { return p < IRP_COUNT ? &TABLE[p] : NULL; }
