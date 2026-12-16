/* Receiving a firmware image over BLE into the inactive slot (openspec/changes/archive/2026-12-16-add-web-fw-update,
 * docs/ble_protocol.md, characteristic `ota`). Pure logic: flash access goes through ota_flash_t, so the host
 * tests run it on an array. Every write of the characteristic is one command; the first byte says which:
 *
 *   begin  0x01  slot u8, size u32 LE, sha256[32]      (38 bytes)  slot must be the one not running
 *   data   0x02  offset u32 LE, bytes[1..OTA_DATA_MAX]           offsets strictly in order from 0;
 *                                                                  length a multiple of 4 except the last
 *   end    0x03                                        (1 byte)   all bytes received, SHA-256 of the slot
 *                                                                  as read back from flash must match
 *
 * Erasing goes in 4 KB blocks as data arrives; the hash is computed while writing (from flash, so it also
 * checks the write), so `end` is quick and the BLE link is never blocked for long. A new `begin` starts over.
 *
 * The first word of the slot (`j handle_reset`, what the bootloader looks at) is held in RAM and written only by
 * an accepted `end`: until then the slot looks empty, so a broken-off or rejected upload can never be started,
 * even if the slot record in DataFlash is damaged later (review 15.12.2026). */
#ifndef OTA_H
#define OTA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sha256.h"
#include "slot.h"

#define OTA_CMD_BEGIN 0x01
#define OTA_CMD_DATA  0x02
#define OTA_CMD_END   0x03

#define OTA_BEGIN_LEN 38
#define OTA_DATA_HDR  5
#define OTA_DATA_MAX  240 /* fits ATT MTU 247 (BLE_BUFF_MAX_LEN 251): 3 + 5 + 236 used by the page */
#define OTA_BLOCK     4096
#define OTA_SIZE_MIN  8    /* at least the first word and something after it */

typedef struct {
    int (*erase)(uint32_t addr, uint32_t len);                       /* 0 = ok */
    int (*write)(uint32_t addr, const uint32_t *buf, uint32_t len);  /* len multiple of 4, buf in RAM */
    void (*read)(uint32_t addr, void *buf, uint32_t len);
} ota_flash_t;

typedef struct {
    const ota_flash_t *fl;
    uint8_t running;   /* slot this firmware runs from */
    bool open;         /* begin received, end not yet */
    uint8_t slot;
    uint32_t size, received, erased;
    uint32_t first;    /* first word of the image, written last */
    uint8_t want[SHA256_LEN];
    sha256_t sha;
    uint32_t buf[OTA_DATA_MAX / 4]; /* flash write buffer: RAM, 4-byte aligned, not on the 512-byte stack */
} ota_t;

void ota_init(ota_t *o, const ota_flash_t *fl, uint8_t running);
/* One write of the characteristic. NULL if accepted, else the reason for the log (ATT error 0x80).
 * After an accepted `end`, *staged is true and rec holds the slot record to write: {active = running,
 * trial = new slot}; the caller writes it and restarts. */
const char *ota_write(ota_t *o, const uint8_t *buf, size_t len, uint8_t rec[SLOT_RECORD_LEN], bool *staged);
#endif
