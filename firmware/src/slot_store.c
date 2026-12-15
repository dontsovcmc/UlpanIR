#include "slot_store.h"
#include <string.h>
#include "CH59x_common.h"
#include "log.h"

#define REC_WORDS ((SLOT_RECORD_LEN + 3) / 4) /* SDK buffers: RAM, 4-byte aligned */

extern void _start(void); /* vendor/ch592/Startup/startup_CH592.S, first word of the slot */

uint8_t slot_running(void) { return slot_of_addr((uint32_t)(uintptr_t)_start); }

void slot_store_read(uint8_t rec[SLOT_RECORD_LEN]) {
    uint32_t buf[REC_WORDS];
    EEPROM_READ(SLOT_RECORD_OFFSET, buf, SLOT_RECORD_LEN);
    memcpy(rec, buf, SLOT_RECORD_LEN);
}

const char *slot_store_write(const uint8_t rec[SLOT_RECORD_LEN]) {
    uint32_t buf[REC_WORDS];
    memcpy(buf, rec, SLOT_RECORD_LEN);
    if (EEPROM_ERASE(SLOT_RECORD_OFFSET, EEPROM_BLOCK_SIZE) != 0) return "slot record erase failed";
    if (EEPROM_WRITE(SLOT_RECORD_OFFSET, buf, SLOT_RECORD_LEN) != 0) return "slot record write failed";
    return NULL;
}

void slot_confirm_running(void) {
    uint8_t rec[SLOT_RECORD_LEN], out[SLOT_RECORD_LEN];
    uint8_t mine = slot_running();
    slot_store_read(rec);
    if (!slot_confirm(rec, mine, out)) {
        LOG("slot %c (active)", mine == SLOT_B ? 'B' : 'A');
        return;
    }
    const char *err = slot_store_write(out);
    (void)err; /* only for the log (LOG=0 builds drop it) */
    LOG("slot %c: confirmed as active%s%s", mine == SLOT_B ? 'B' : 'A', err ? ": " : "", err ? err : "");
}
