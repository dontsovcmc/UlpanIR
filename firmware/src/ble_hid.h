/* Bluetooth mode (openspec add-ble-hid-modes): the remote is a keyboard or a remote control of a laptop or phone
 * (HID over GATT). Started by main when the mode is "Bluetooth"; never returns: the session ends by switching the
 * remote off, or by a restart into the config mode (both buttons 4 s). */
#ifndef BLE_HID_H
#define BLE_HID_H
#include "settings.h"

/* Written to R8_GLOB_RESET_KEEP (kept through a software reset) before the session restarts the chip for the config
 * mode (both buttons 4 s, design.md decision 9); main reads and clears it. */
#define HID_RESET_TO_CONFIG 0xC5

void ble_hid_run(settings_t *settings);
#endif
