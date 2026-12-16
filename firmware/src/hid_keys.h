/* Keys of the "Bluetooth" mode (openspec add-ble-hid-modes, design.md decisions 1-2): one table, like
 * ir_protocols[]. The numbers are stored in the settings block v3 and are the same in web/protocol.js (KEYS).
 * A new key is a new row here, a row in web/protocol.js and a text in web/i18n.js. */
#ifndef HID_KEYS_H
#define HID_KEYS_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HID_KEY_NEXT = 0,    /* next slide: keyboard "right arrow" */
    HID_KEY_PREV = 1,    /* previous slide: keyboard "left arrow" */
    HID_KEY_SHUTTER = 2, /* camera shutter: consumer "volume up" */
    HID_KEY_PAGE_UP = 3,   /* keyboard "Page Up": slides, some programs and clickers use it (fw 0.7.0) */
    HID_KEY_PAGE_DOWN = 4, /* keyboard "Page Down" */
    HID_KEY_VIDEO = 5,     /* iPhone video: consumer "volume down" held while the button is down (QuickTake) */
    HID_KEY_ENTER = 6,     /* keyboard "Enter" */
    HID_KEY_NONE = 7,      /* not used: the button sends nothing */
    HID_KEY_COUNT
} hid_key_t;

typedef enum { HID_REPORT_KEYBOARD = 0, HID_REPORT_CONSUMER = 1, HID_REPORT_NONE = 2 } hid_report_t;

typedef struct {
    hid_report_t report;
    uint16_t code; /* keyboard usage (page 0x07) or consumer usage (page 0x0C) */
    bool hold;     /* pressed while the button is down, released with it; else pressed and released at once */
} hid_key_info_t;

/* NULL for a number outside the table. */
const hid_key_info_t *hid_key(uint8_t key);

/* What the remote presents itself as (report map, appearance). The host caches it with the bond, so a change of
 * the kind needs a new pairing (design.md decision 5). */
typedef enum {
    HID_KIND_KEYBOARD = 0, /* at least one keyboard key: keyboard + consumer reports */
    HID_KIND_REMOTE = 1,   /* consumer keys only: the phone keeps its on-screen keyboard */
} hid_kind_t;

hid_kind_t hid_kind(uint8_t key_a, uint8_t key_b);
#endif
