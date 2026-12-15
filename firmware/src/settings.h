/* Remote settings: block v1 (BLE characteristic `config`) and its DataFlash record (one copy + CRC).
 * Format and error codes: docs/ble_protocol.md. Pure logic, no hardware access. */
#ifndef SETTINGS_H
#define SETTINGS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_VERSION    1
#define SETTINGS_BLOCK_LEN  11
#define SETTINGS_RECORD_LEN 13 /* block + crc u16 */
#define SETTINGS_REPEAT_HZ_MIN 1
#define SETTINGS_REPEAT_HZ_MAX 10

/* Checks return NULL when all is well, or a short reason for the log ("repeat_hz not in 1..10").
 * Over BLE any reason becomes one ATT error: the page itself tells the user what is wrong. */

typedef enum { REPEAT_FULL_FRAME = 0, REPEAT_NEC_CODE = 1 } repeat_mode_t;

/* IR protocol of a button. Numbers are those of Flipper Zero (InfraredProtocol), so names and numbers of Flipper-IRDB
 * carry over; 14 exist there, this firmware sends three. A protocol it cannot send is rejected when the block is parsed. */
typedef enum {
    IRP_NEC = 0,       /* 8-bit address (+ its inverse), 8-bit command (+ its inverse) */
    IRP_NECEXT = 1,    /* 16-bit address, 8-bit command */
    IRP_KASEIKYO = 11, /* 48-bit frame (Panasonic TV): address = (device << 8) | subdevice, command = function */
} ir_protocol_t;

typedef struct {
    bool assigned;
    ir_protocol_t protocol;
    uint16_t address;
    uint8_t command;
} button_code_t;

bool ir_protocol_supported(unsigned protocol);
const char *ir_protocol_name(ir_protocol_t protocol); /* Flipper-IRDB spelling: NEC, NECext, Kaseikyo */

typedef struct {
    button_code_t a, b;
    uint8_t repeat_hz;
    repeat_mode_t repeat_mode;
} settings_t;

void settings_defaults(settings_t *s);
/* Validates and decodes a block; NULL if valid, else the reason, and *out is left untouched. */
const char *settings_parse(const uint8_t *buf, size_t len, settings_t *out);
void settings_serialize(const settings_t *s, uint8_t out[SETTINGS_BLOCK_LEN]);

uint16_t settings_crc16(const uint8_t *data, size_t len); /* CRC-16/CCITT-FALSE */
void settings_record_pack(const settings_t *s, uint8_t out[SETTINGS_RECORD_LEN]);
/* True and *out = stored settings if the CRC matches and the block is valid; otherwise false and defaults
 * (clean chip, or a write interrupted by pulling the battery: the remote is simply configured again). */
bool settings_record_unpack(const uint8_t in[SETTINGS_RECORD_LEN], settings_t *out);
#endif
