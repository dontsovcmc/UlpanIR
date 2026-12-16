#include "hid_keys.h"
#include <stddef.h>

static const hid_key_info_t keys[HID_KEY_COUNT] = {
    [HID_KEY_NEXT] = {HID_REPORT_KEYBOARD, 0x4F, false},    /* Keyboard RightArrow */
    [HID_KEY_PREV] = {HID_REPORT_KEYBOARD, 0x50, false},    /* Keyboard LeftArrow */
    [HID_KEY_SHUTTER] = {HID_REPORT_CONSUMER, 0xE9, false}, /* Volume Increment: camera apps of iOS and Android shoot */
    [HID_KEY_PAGE_UP] = {HID_REPORT_KEYBOARD, 0x4B, false},   /* Keyboard PageUp */
    [HID_KEY_PAGE_DOWN] = {HID_REPORT_KEYBOARD, 0x4E, false}, /* Keyboard PageDown */
    /* Volume Decrement held: the iPhone camera records video while it is down (QuickTake), stops on release */
    [HID_KEY_VIDEO] = {HID_REPORT_CONSUMER, 0xEA, true},
    [HID_KEY_ENTER] = {HID_REPORT_KEYBOARD, 0x28, false}, /* Keyboard Return (ENTER) */
    [HID_KEY_NONE] = {HID_REPORT_NONE, 0, false},          /* not used */
};

const hid_key_info_t *hid_key(uint8_t key) { return key < HID_KEY_COUNT ? &keys[key] : NULL; }

static int is_keyboard(uint8_t key) {
    const hid_key_info_t *k = hid_key(key);
    return k && k->report == HID_REPORT_KEYBOARD;
}

hid_kind_t hid_kind(uint8_t key_a, uint8_t key_b) {
    return is_keyboard(key_a) || is_keyboard(key_b) ? HID_KIND_KEYBOARD : HID_KIND_REMOTE;
}
