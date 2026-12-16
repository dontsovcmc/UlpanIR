/* Sleep between radio events (openspec add-ble-hid-modes, design.md decision 7). Replaces the SDK's HAL/SLEEP.c:
 * the same code, plus a switch, because the sleep is wanted only in the Bluetooth session. The config mode keeps the
 * chip awake: its IR test frames run on timers that stop in sleep. Built with HAL_SLEEP=FALSE (make SLEEP=0), the
 * stack never calls it. */
#ifndef HAL_SLEEP_H
#define HAL_SLEEP_H
#include <stdbool.h>
void hal_sleep_allow(bool on);
#endif
