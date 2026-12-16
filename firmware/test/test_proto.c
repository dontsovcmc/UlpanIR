/* Host tests: BLE characteristic logic of docs/ble_protocol.md (config, status, test, name, VBAT). */
#include "proto.h"
#include "config.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
            fails++;                                                \
        }                                                           \
    } while (0)

/* block v3: IR mode, keys next/previous, A = NEC 0x32/0x02, B = NEC 0x32/0x03 */
static const uint8_t EXAMPLE[SETTINGS_BLOCK_LEN] = {0x03, 0x00, 0x00, 0x01, 0x01, 0x32, 0, 0, 0, 0x02, 0x00,
                                                    0x01, 0x32, 0, 0, 0, 0x03, 0x00};

static int save_calls;
static const char *save_result;
static settings_t saved;
static const char *fake_save(const settings_t *s) {
    save_calls++;
    saved = *s;
    return save_result;
}

static int forget_calls;
static void fake_forget(void) { forget_calls++; }

static void test_uuid_le(void) {
    /* d5e80001-b2f6-4b31-98c6-7923e11860fc, little-endian as the stack stores it */
    static const uint8_t want[16] = {0xfc, 0x60, 0x18, 0xe1, 0x23, 0x79, 0xc6, 0x98,
                                     0x31, 0x4b, 0xf6, 0xb2, 0x01, 0x00, 0xe8, 0xd5};
    uint8_t u[16];
    proto_uuid(PROTO_UUID_SERVICE, u);
    CHECK(memcmp(u, want, 16) == 0);
    proto_uuid(PROTO_UUID_TEST, u);
    CHECK(u[12] == 0x05 && u[13] == 0x00 && u[15] == 0xd5);
}

static void test_config_write_ok(void) {
    settings_t work;
    settings_defaults(&work);
    save_calls = 0;
    save_result = NULL;
    forget_calls = 0;
    CHECK(proto_config_write(EXAMPLE, sizeof(EXAMPLE), &work, fake_save, fake_forget) == NULL);
    CHECK(save_calls == 1 && saved.a.command == 0x02 && work.a.assigned && work.b.command == 0x03);
    CHECK(forget_calls == 0); /* same keys as the defaults */
}

/* spec "Смена вида устройства стирает сопряжение": only a change keyboard <-> shutters-only forgets the bond. */
static void test_config_write_forgets_bond_on_kind_change(void) {
    settings_t work;
    settings_defaults(&work); /* A next, B previous: keyboard */
    uint8_t b[SETTINGS_BLOCK_LEN];
    memcpy(b, EXAMPLE, sizeof(b));
    save_result = NULL;
    forget_calls = 0;

    b[1] = MODE_BLE; /* IR -> Bluetooth: bond kept */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 0);
    b[2] = HID_KEY_PREV;
    b[3] = HID_KEY_NEXT; /* buttons swapped: bond kept */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 0);
    b[3] = HID_KEY_SHUTTER; /* one arrow left: still a keyboard */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 0);
    b[2] = HID_KEY_SHUTTER; /* shutters only: remote */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 1);
    CHECK(work.key_a == HID_KEY_SHUTTER && work.key_b == HID_KEY_SHUTTER);
    b[1] = MODE_IR; /* back to IR, keys the same: bond kept */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 1);
    b[2] = HID_KEY_NEXT; /* keyboard again */
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) == NULL && forget_calls == 2);

    b[2] = HID_KEY_SHUTTER; /* the save fails: nothing forgotten */
    save_result = "flash write failed";
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) != NULL && forget_calls == 2);
    save_result = NULL;
}

static void test_config_write_invalid_keeps_settings(void) {
    settings_t work;
    settings_defaults(&work);
    settings_t before = work;
    uint8_t b[SETTINGS_BLOCK_LEN];
    memcpy(b, EXAMPLE, sizeof(b));
    b[5] = 0x00;
    b[6] = 0x01; /* NEC address 0x100: wider than 8 bits */
    save_calls = 0;
    CHECK(proto_config_write(b, sizeof(b), &work, fake_save, fake_forget) != NULL);
    CHECK(save_calls == 0 && memcmp(&work, &before, sizeof(work)) == 0);
}

static void test_config_write_flash_error_keeps_settings(void) {
    settings_t work;
    settings_defaults(&work);
    settings_t before = work;
    save_result = "flash write failed";
    CHECK(proto_config_write(EXAMPLE, sizeof(EXAMPLE), &work, fake_save, fake_forget) == save_result);
    CHECK(memcmp(&work, &before, sizeof(work)) == 0);
    save_result = NULL;
}

static void test_config_read(void) {
    settings_t work;
    settings_parse(EXAMPLE, sizeof(EXAMPLE), &work);
    uint8_t out[SETTINGS_BLOCK_LEN];
    proto_config_read(&work, out);
    CHECK(memcmp(out, EXAMPLE, sizeof(out)) == 0);
}

static void test_status(void) {
    uint8_t out[PROTO_STATUS_LEN];
    proto_status(2873, 1, out);
    CHECK(PROTO_STATUS_LEN == 7);
    CHECK(out[0] == 1 && out[1] == FW_VERSION_MAJOR && out[2] == FW_VERSION_MINOR && out[3] == FW_VERSION_PATCH);
    CHECK(out[4] == (2873 & 0xFF) && out[5] == (2873 >> 8));
    CHECK(out[6] == 1); /* running from slot B */
}

static void test_test_write(void) {
    settings_t work;
    settings_defaults(&work); /* nothing saved yet */
    button_code_t code;
    /* 1 byte: current working settings -> A not assigned */
    uint8_t one[1] = {0};
    CHECK(proto_test_write(one, 1, &work, &code) != NULL);
    /* 19 bytes: code from the page's unsaved block */
    uint8_t withblock[1 + SETTINGS_BLOCK_LEN];
    withblock[0] = 1;
    memcpy(withblock + 1, EXAMPLE, SETTINGS_BLOCK_LEN);
    CHECK(proto_test_write(withblock, sizeof(withblock), &work, &code) == NULL);
    CHECK(code.assigned && code.address == 0x32 && code.command == 0x03);
    CHECK(!work.a.assigned); /* nothing stored */
    /* errors */
    withblock[0] = 2;
    CHECK(proto_test_write(withblock, sizeof(withblock), &work, &code) != NULL);
    CHECK(proto_test_write(withblock, 5, &work, &code) != NULL);
    withblock[0] = 0;
    withblock[1] = 2; /* block version 2 in the passed block */
    CHECK(proto_test_write(withblock, sizeof(withblock), &work, &code) != NULL);
}

static void test_adv_name(void) {
    /* MAC 11:22:33:44:AB:CD stored LSB first: last 4 hex digits "ABCD" */
    const uint8_t mac[6] = {0xCD, 0xAB, 0x44, 0x33, 0x22, 0x11};
    char name[PROTO_NAME_LEN + 1];
    proto_adv_name(mac, name);
    CHECK(strcmp(name, "UlpanIR_ABCD") == 0);
}

static void test_vbat_mv(void) {
    /* WCH PDF_DataLogger BAT.h: 2755 -> 2.5 V, 2706 -> 2.4 V, 2658 -> 2.3 V, 2024 -> 1.0 V (-12 dB gain) */
    CHECK(proto_vbat_mv(2755) >= 2495 && proto_vbat_mv(2755) <= 2505);
    CHECK(proto_vbat_mv(2706) >= 2395 && proto_vbat_mv(2706) <= 2405);
    CHECK(proto_vbat_mv(2658) >= 2295 && proto_vbat_mv(2658) <= 2305);
    CHECK(proto_vbat_mv(2024) >= 995 && proto_vbat_mv(2024) <= 1005);
    CHECK(proto_vbat_mv(0) == 0); /* below the range: clamp, no wrap-around */
}

static void test_battery_percent(void) {
    CHECK(proto_battery_percent(3300) == 100);
    CHECK(proto_battery_percent(3000) == 100);
    CHECK(proto_battery_percent(2500) == 50); /* spec "Ноутбук показывает заряд" */
    CHECK(proto_battery_percent(2009) == 0);
    CHECK(proto_battery_percent(2000) == 0);
    CHECK(proto_battery_percent(1500) == 0);
}

static void test_ping_off(void) {
    const uint8_t off[] = {PROTO_PING_OFF}, keep[] = {0x00}, two[] = {PROTO_PING_OFF, 0x00};
    CHECK(proto_ping_off(off, 1));
    CHECK(!proto_ping_off(keep, 1)); /* the page's 30 s ping */
    CHECK(!proto_ping_off(two, 2));
    CHECK(!proto_ping_off(off, 0));
}

int main(void) {
    test_uuid_le();
    test_config_write_ok();
    test_config_write_forgets_bond_on_kind_change();
    test_config_write_invalid_keeps_settings();
    test_config_write_flash_error_keeps_settings();
    test_config_read();
    test_status();
    test_test_write();
    test_adv_name();
    test_vbat_mv();
    test_ping_off();
    test_battery_percent();
    if (fails) {
        printf("test_proto: %d failure(s)\n", fails);
        return 1;
    }
    printf("test_proto: ok\n");
    return 0;
}
