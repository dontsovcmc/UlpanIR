/* IR protocols and their characteristics (docs/ir_protocols.md). Numbers and names are Flipper Zero's
 * (InfraredProtocol; "protocol:" of Flipper-IRDB), so codes from the base are used as they are. */
#ifndef IR_PROTOCOLS_H
#define IR_PROTOCOLS_H
#include <stdint.h>

typedef enum {
    IRP_NEC = 0,
    IRP_NECEXT = 1,
    IRP_NEC42 = 2,
    IRP_NEC42EXT = 3,
    IRP_SAMSUNG32 = 4,
    IRP_RC6 = 5,
    IRP_RC5 = 6,
    IRP_RC5X = 7,
    IRP_SIRC = 8,
    IRP_SIRC15 = 9,
    IRP_SIRC20 = 10,
    IRP_KASEIKYO = 11,
    IRP_RCA = 12,
    IRP_PIONEER = 13,
    IRP_COUNT
} ir_protocol_t;

typedef enum {
    HOLD_REPEAT_CODE, /* held: a short repeat signal without address and command */
    HOLD_FULL_FRAME,  /* held: the same frame again */
    HOLD_TOGGLE,      /* held: the same frame with the same toggle bit; a new press flips the bit (RC5, RC6) */
} ir_hold_t;

#define IR_PERIOD_DEFAULT_MS 100 /* no published period: owner's decision, 15.12.2026 */

typedef struct {
    const char *name;
    uint32_t carrier_hz;
    uint8_t address_bits, command_bits;
    ir_hold_t hold;
    uint16_t period_ms; /* start of a frame to the start of the next one while held */
    uint8_t min_frames; /* sent even for a short press */
} ir_protocol_info_t;

/* NULL for a number that is not a protocol. */
const ir_protocol_info_t *ir_protocol(unsigned protocol);
#endif
