/* Remote settings: block v2 (BLE characteristic `config`) and its DataFlash record (one copy + CRC).
 * Format and error codes: docs/ble_protocol.md. Pure logic, no hardware access.
 * Holding a button follows the protocol (docs/ir_protocols.md): the block has no repeat settings. */
#ifndef SETTINGS_H
#define SETTINGS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ir_protocols.h"

#define SETTINGS_VERSION    2
#define SETTINGS_BUTTON_LEN 7  /* flags u8, address u32, command u16 */
#define SETTINGS_BLOCK_LEN  15 /* version + 2 buttons */
#define SETTINGS_RECORD_LEN 17 /* block + crc u16 */

/* Checks return NULL when all is well, or a short reason for the log ("address wider than the protocol").
 * Over BLE any reason becomes one ATT error: the page itself tells the user what is wrong. */

typedef struct {
    bool assigned;
    ir_protocol_t protocol;
    uint32_t address; /* as in Flipper-IRDB, at most ir_protocol()->address_bits wide */
    uint16_t command; /* at most ir_protocol()->command_bits wide */
} button_code_t;

typedef struct {
    button_code_t a, b;
} settings_t;

void settings_defaults(settings_t *s);
/* Validates and decodes a block; NULL if valid, else the reason, and *out is left untouched. */
const char *settings_parse(const uint8_t *buf, size_t len, settings_t *out);
void settings_serialize(const settings_t *s, uint8_t out[SETTINGS_BLOCK_LEN]);

uint16_t settings_crc16(const uint8_t *data, size_t len); /* CRC-16/CCITT-FALSE */
void settings_record_pack(const settings_t *s, uint8_t out[SETTINGS_RECORD_LEN]);
/* True and *out = stored settings if the CRC matches and the block is valid; otherwise false and defaults
 * (clean chip, a record of another version, or a write interrupted by pulling the battery). */
bool settings_record_unpack(const uint8_t in[SETTINGS_RECORD_LEN], settings_t *out);
#endif
