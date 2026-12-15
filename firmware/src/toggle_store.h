/* RC5/RC6 toggle bit in DataFlash (toggle_log.h). */
#ifndef TOGGLE_STORE_H
#define TOGGLE_STORE_H
#include <stdbool.h>
/* The toggle bit for a new press; records the press, so the next one gets the other value. */
bool toggle_next(void);
#endif
