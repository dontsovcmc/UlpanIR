/* Bluetooth mode (openspec add-ble-hid-modes): the remote is a keyboard or a remote control of a laptop or phone
 * (HID over GATT). Started by main when the mode is "Bluetooth"; never returns: the session ends by switching the
 * remote off, or by a restart into the config mode (both buttons 4 s). */
#ifndef BLE_HID_H
#define BLE_HID_H
#include "settings.h"
void ble_hid_run(settings_t *settings);
#endif
