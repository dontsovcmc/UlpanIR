/* Host tests for the key table and the device kind (openspec add-ble-hid-modes, design.md decision 2). */
#include "hid_keys.h"
#include <stdio.h>

static int fails;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
            fails++;                                                \
        }                                                           \
    } while (0)

int main(void) {
    CHECK(hid_key(HID_KEY_NEXT)->report == HID_REPORT_KEYBOARD && hid_key(HID_KEY_NEXT)->code == 0x4F);
    CHECK(hid_key(HID_KEY_PREV)->report == HID_REPORT_KEYBOARD && hid_key(HID_KEY_PREV)->code == 0x50);
    CHECK(hid_key(HID_KEY_SHUTTER)->report == HID_REPORT_CONSUMER && hid_key(HID_KEY_SHUTTER)->code == 0xE9);
    CHECK(hid_key(HID_KEY_COUNT) == NULL && hid_key(0xFF) == NULL);

    /* keyboard as soon as one button has an arrow; remote only with two shutters. Same table in protocol.test.mjs */
    CHECK(hid_kind(HID_KEY_NEXT, HID_KEY_PREV) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_PREV, HID_KEY_NEXT) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_NEXT, HID_KEY_SHUTTER) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_SHUTTER, HID_KEY_PREV) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_SHUTTER, HID_KEY_SHUTTER) == HID_KIND_REMOTE);
    if (fails) return 1;
    printf("test_hid_keys: ok\n");
    return 0;
}
