/* HID service (HID over GATT) of the Bluetooth mode (openspec add-ble-hid-modes, design.md decision 2).
 * Built like the SDK examples EVT/EXAM/BLE/HID_Keyboard and HID_Consumer (hidkbdservice.c, hidconsumerservice.c);
 * our own file because the report map depends on the device kind: keyboard + consumer, or consumer only. */
#ifndef HID_SERVICE_H
#define HID_SERVICE_H
#include <stdbool.h>
#include <stdint.h>
#include "hid_keys.h"

#define HID_RPT_ID_KEYBOARD 1 /* 8 bytes: modifiers, reserved, 6 keys */
#define HID_RPT_ID_CONSUMER 2 /* 2 bytes: one consumer usage, 0 = released */
#define HID_KEYBOARD_LEN    8
#define HID_CONSUMER_LEN    2

/* After HidDev_Init (it adds the battery service, which the HID service includes). */
void hid_service_add(hid_kind_t kind);
/* The host has switched on the notifications of the report the keys go to: keys can be sent. */
bool hid_service_ready(uint16_t conn_handle);
#endif
