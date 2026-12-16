/* UlpanIR bootloader at 0x00000 (16 KB, ld/boot.ld), flashed once by cable, never over the air.
 * Reads the slot record from DataFlash, clears a pending trial, jumps to slot A or B (src/slot.h,
 * openspec/changes/archive/2026-12-16-add-web-fw-update/design.md, decisions 3 and 6). Sets the same 60 MHz clock as the
 * application before touching DataFlash (as the WCH IAP example does); pins and interrupts are left alone:
 * the application's own startup sets everything up again (sp, gp, mtvec, .data, .bss). */
#include <string.h>
#include "CH59x_common.h"
#include "slot.h"

#define REC_WORDS ((SLOT_RECORD_LEN + 3) / 4) /* SDK buffers: RAM, 4-byte aligned */

/* Clear the trial mark: erase the whole 4 KB block (the SDK hangs on shorter erases on QFN-28 chips,
 * ISP592.h), write, read back. False if any step failed. */
static bool write_record(const uint8_t rec[SLOT_RECORD_LEN]) {
    uint32_t buf[REC_WORDS], check[REC_WORDS];
    memcpy(buf, rec, SLOT_RECORD_LEN);
    if (EEPROM_ERASE(SLOT_RECORD_OFFSET, EEPROM_BLOCK_SIZE) != 0) return false;
    if (EEPROM_WRITE(SLOT_RECORD_OFFSET, buf, SLOT_RECORD_LEN) != 0) return false;
    EEPROM_READ(SLOT_RECORD_OFFSET, check, SLOT_RECORD_LEN);
    return memcmp(check, rec, SLOT_RECORD_LEN) == 0;
}

int main(void) {
    SetSysClock(CLK_SOURCE_PLL_60MHz);
    uint32_t buf[REC_WORDS];
    EEPROM_READ(SLOT_RECORD_OFFSET, buf, SLOT_RECORD_LEN);
    slot_boot_t d = slot_boot_decide((const uint8_t *)buf, *(const volatile uint32_t *)SLOT_A_ADDR,
                                     *(const volatile uint32_t *)SLOT_B_ADDR);
    uint8_t run = d.run;
    /* Trial pending but its mark could not be cleared: never run the trial (it would be retried on every
     * start with no way back), stay on the confirmed slot. */
    if (d.rewrite && !write_record(d.record)) run = d.fallback;
    ((void (*)(void))slot_addr(run))();
    for (;;) {
    }
}
