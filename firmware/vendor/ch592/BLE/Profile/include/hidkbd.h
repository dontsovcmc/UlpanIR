/* Not from the SDK. hiddev.c of EVT/EXAM/BLE/HID_Keyboard includes the example's application header "hidkbd.h";
 * this stand-in declares the one hook we added to hiddev.c (vendor/ch592/VERSION). The example header's
 * START_DEVICE_EVT has the same value as hiddev.c's own, so nothing else is needed. */
#ifndef HIDKBD_H
#define HIDKBD_H
#include <stdint.h>
/* Pairing state from the bond manager (GAPBOND_PAIRING_STATE_*), forwarded by hiddev.c; src/ble_hid.c. */
void hid_pair_state(uint8_t state, uint8_t status);
#endif
