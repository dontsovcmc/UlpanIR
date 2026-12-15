#include "toggle_store.h"
#include "CH59x_common.h"
#include "toggle_log.h"

/* Block 1 of DataFlash (block 0 holds the settings record; BLE bonding storage is off, BLE_SNV=0). */
#define LOG_OFFSET 0x1000

static bool word_used(uint16_t i, void *ctx) {
    (void)ctx;
    uint32_t w;
    EEPROM_READ(LOG_OFFSET + 4u * i, &w, 4);
    return w != 0xFFFFFFFFu; /* erased DataFlash reads as 0xFF */
}

bool toggle_next(void) {
    uint16_t n = toggle_log_count(word_used, 0);
    bool toggle = (n & 1) != 0;
    if (n >= TOGGLE_LOG_WORDS) { /* full: TOGGLE_LOG_WORDS is even, so the parity goes on unbroken */
        EEPROM_ERASE(LOG_OFFSET, EEPROM_BLOCK_SIZE);
        n = 0;
        toggle = false;
    }
    uint32_t zero = 0;
    EEPROM_WRITE(LOG_OFFSET + 4u * n, &zero, 4);
    return toggle;
}
