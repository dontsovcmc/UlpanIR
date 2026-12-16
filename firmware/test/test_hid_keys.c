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
    CHECK(hid_key(HID_KEY_PAGE_UP)->report == HID_REPORT_KEYBOARD && hid_key(HID_KEY_PAGE_UP)->code == 0x4B);
    CHECK(hid_key(HID_KEY_PAGE_DOWN)->report == HID_REPORT_KEYBOARD && hid_key(HID_KEY_PAGE_DOWN)->code == 0x4E);
    CHECK(hid_key(HID_KEY_VIDEO)->report == HID_REPORT_CONSUMER && hid_key(HID_KEY_VIDEO)->code == 0xEA);
    CHECK(HID_KEY_PAGE_UP == 3 && HID_KEY_PAGE_DOWN == 4 && HID_KEY_VIDEO == 5); /* stored numbers, = web/protocol.js */
    /* only the video is held while the button is down: an arrow held would make the laptop repeat it */
    CHECK(hid_key(HID_KEY_VIDEO)->hold);
    CHECK(!hid_key(HID_KEY_NEXT)->hold && !hid_key(HID_KEY_PREV)->hold && !hid_key(HID_KEY_SHUTTER)->hold);
    CHECK(!hid_key(HID_KEY_PAGE_UP)->hold && !hid_key(HID_KEY_PAGE_DOWN)->hold);
    CHECK(HID_KEY_ENTER == 6 && hid_key(HID_KEY_ENTER)->report == HID_REPORT_KEYBOARD && hid_key(HID_KEY_ENTER)->code == 0x28);
    CHECK(!hid_key(HID_KEY_ENTER)->hold);
    CHECK(HID_KEY_NONE == 7 && hid_key(HID_KEY_NONE)->report == HID_REPORT_NONE); /* "not used": sends nothing */
    CHECK(hid_key(HID_KEY_COUNT) == NULL && hid_key(0xFF) == NULL);

    /* keyboard as soon as one button has an arrow; remote only with two shutters. Same table in protocol.test.mjs */
    CHECK(hid_kind(HID_KEY_NEXT, HID_KEY_PREV) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_PREV, HID_KEY_NEXT) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_NEXT, HID_KEY_SHUTTER) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_SHUTTER, HID_KEY_PREV) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_SHUTTER, HID_KEY_SHUTTER) == HID_KIND_REMOTE);
    CHECK(hid_kind(HID_KEY_VIDEO, HID_KEY_SHUTTER) == HID_KIND_REMOTE);
    CHECK(hid_kind(HID_KEY_PAGE_UP, HID_KEY_VIDEO) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_SHUTTER, HID_KEY_PAGE_DOWN) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_NONE, HID_KEY_NONE) == HID_KIND_REMOTE);
    CHECK(hid_kind(HID_KEY_NONE, HID_KEY_SHUTTER) == HID_KIND_REMOTE);
    CHECK(hid_kind(HID_KEY_NEXT, HID_KEY_NONE) == HID_KIND_KEYBOARD);
    CHECK(hid_kind(HID_KEY_ENTER, HID_KEY_SHUTTER) == HID_KIND_KEYBOARD);
    if (fails) return 1;
    printf("test_hid_keys: ok\n");
    return 0;
}
