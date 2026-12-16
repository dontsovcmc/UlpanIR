/* Build-time constants. Button codes and repeats live in DataFlash settings (src/settings.h,
 * docs/ble_protocol.md) and are written over BLE. */
#ifndef CONFIG_H
#define CONFIG_H
#define DEBOUNCE_MS      20
#define CONFIG_HOLD_MS   4000   /* both buttons this long -> BLE configuration mode */
#define IR_CARRIER_HZ    38000 /* until the first frame; then each frame sets its protocol's carrier */

/* Bluetooth mode (openspec add-ble-hid-modes, design.md decisions 3-4). */
#define HID_CHORD_MS       80     /* a single button counts only after this long without the other one */
#define HID_FIRST_PRESS_MS 5000   /* the press that woke the remote is sent if the link comes within this */
#define HID_SEARCH_MS      30000  /* no host connected this long after waking -> off */
#ifndef HID_IDLE_MS
#define HID_IDLE_MS        3600000 /* linked, no press this long -> off (make HID_IDLE_MS=120000 for the check) */
#endif
#define HID_BLINK_ON_MS    100    /* searching: 0.1 s on, 0.9 s off */
#define HID_BLINK_PERIOD_MS 1000
#define HID_FLASH_MS       50     /* a key that reached the host */

/* Firmware version reported by the BLE `status` characteristic. */
#define FW_VERSION_MAJOR 0
#define FW_VERSION_MINOR 6
#define FW_VERSION_PATCH 0

/* make TEST_CODES=1: on a clean chip (no valid settings in flash) use these codes instead of
 * "not assigned", so the IR checks of add-ir-nec-transmit can be done before BLE works.
 * Nothing is written to flash. Test values from the ir-transmit spec scenario. */
#define TEST_CODE_A_ADDRESS 0x32
#define TEST_CODE_A_COMMAND 0x02
#define TEST_CODE_B_ADDRESS 0x32
#define TEST_CODE_B_COMMAND 0x03
#endif
