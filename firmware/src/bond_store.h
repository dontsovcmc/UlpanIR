/* Bonds of the Bluetooth mode in DataFlash (openspec add-ble-hid-modes, design.md decisions 5-6): the BLE library's
 * SNV block at offset BLE_SNV_ADDR (0x7000, the last 4 KB block). Erased directly, not by
 * GAPBondMgr_SetParameter(GAPBOND_ERASE_ALLBONDS): with a link open the stack may postpone that erase to the
 * disconnect, and the config mode switches the remote off right after the page disconnects. */
#ifndef BOND_STORE_H
#define BOND_STORE_H
#include <stdbool.h>
#include "HAL.h"

/* The whole 4 KB block: on a CH592A shorter erases hang (ISP592.h). Returns false on a flash error. */
static inline bool bond_store_erase(void) { return EEPROM_ERASE(BLE_SNV_ADDR, EEPROM_BLOCK_SIZE) == 0; }
#endif
