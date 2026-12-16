/* Two application slots A/B and the record that says which one runs (openspec/changes/archive/2026-12-16-add-web-fw-update,
 * design.md, decisions 1 and 3). Pure logic, no hardware access: used by the bootloader (boot/boot.c), the
 * application (confirm at start, OTA) and the host tests.
 *
 * Code flash: boot 0x00000-0x04000, slot A 0x04000-0x38000, slot B 0x38000-0x6C000 (ld/slotA.ld, ld/slotB.ld, ld/boot.ld).
 * DataFlash offset 0x2000, one 4 KB block (settings at 0x0000, RC5/RC6 toggle log at 0x1000): record of SLOT_RECORD_LEN bytes
 *   0 'S'   1 version 1   2 active slot (0 = A, 1 = B)   3 trial slot (0, 1 or 0xFF = none)
 *   4 crc u16 LE, CRC-16/CCITT-FALSE of bytes 0..3       6..7 zero
 * Update flow: OTA writes the inactive slot, checks SHA-256, writes {active, trial = new}; the bootloader
 * rewrites it to {active, none} and runs the trial slot once; the application confirms by writing
 * {active = its slot, none}. No confirmation (hang, reset) -> the next start runs the old active slot. */
#ifndef SLOT_H
#define SLOT_H
#include <stdbool.h>
#include <stdint.h>

#define SLOT_A    0
#define SLOT_B    1
#define SLOT_NONE 0xFF

#define SLOT_A_ADDR 0x04000u
#define SLOT_B_ADDR 0x38000u
#define SLOT_SIZE   (208u * 1024u)

#define SLOT_RECORD_OFFSET 0x2000u /* DataFlash offset, its own 4 KB erase block */
#define SLOT_RECORD_LEN    8

uint32_t slot_addr(uint8_t slot);
uint8_t slot_other(uint8_t slot);
/* Slot that holds the code at this address (the application passes the address of its _start). */
uint8_t slot_of_addr(uint32_t addr);

void slot_record_pack(uint8_t active, uint8_t trial, uint8_t out[SLOT_RECORD_LEN]);
/* True if the record is whole (marker, version, CRC, slot values); then *active and *trial are set. */
bool slot_record_unpack(const uint8_t in[SLOT_RECORD_LEN], uint8_t *active, uint8_t *trial);

/* First instruction of a slot: the startup file begins with `j handle_reset` (JAL x0 or C.J).
 * Erased or foreign flash is not run. */
bool slot_looks_valid(uint32_t first_word);

typedef struct {
    uint8_t run;     /* slot to jump to */
    bool rewrite;    /* write `record` to DataFlash before jumping */
    uint8_t fallback; /* rewrite failed (trial still pending): run this one instead of `run` */
    uint8_t record[SLOT_RECORD_LEN];
} slot_boot_t;

/* Bootloader decision from the stored record and the first words of both slots. */
slot_boot_t slot_boot_decide(const uint8_t rec[SLOT_RECORD_LEN], uint32_t first_a, uint32_t first_b);

/* Application at start: true if the record must be written (*out) to confirm `mine` as the active slot. */
bool slot_confirm(const uint8_t rec[SLOT_RECORD_LEN], uint8_t mine, uint8_t out[SLOT_RECORD_LEN]);
#endif
