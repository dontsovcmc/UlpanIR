/* Slot record in DataFlash (src/slot.h) on the chip: read, write, confirm the running slot at start. */
#ifndef SLOT_STORE_H
#define SLOT_STORE_H
#include <stdint.h>
#include "slot.h"

/* Slot this image was linked for (address of its _start). */
uint8_t slot_running(void);
void slot_store_read(uint8_t rec[SLOT_RECORD_LEN]);
/* NULL on success, else a reason for the log. */
const char *slot_store_write(const uint8_t rec[SLOT_RECORD_LEN]);
/* Called once at start, before IR and radio: makes the running slot the active one if it is not yet
 * (first start after an update, or after flashing by cable). */
void slot_confirm_running(void);
#endif
