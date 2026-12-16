/* Host tests for the settings block v3 and the flash record (one copy + CRC) (docs/ble_protocol.md). */
#include "settings.h"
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

/* Example from docs/ble_protocol.md: IR mode, keys next/previous, A = NEC 0x32/0x02, B = NEC 0x32/0x03. */
static const uint8_t EXAMPLE[SETTINGS_BLOCK_LEN] = {0x03, 0x00, 0x00, 0x01, 0x01, 0x32, 0, 0, 0, 0x02, 0x00,
                                                    0x01, 0x32, 0, 0, 0, 0x03, 0x00};
/* Panasonic TV power as in Flipper-IRDB: Kaseikyo (11), address 80 02 20 00, command D0 03; B not assigned. */
static const uint8_t PANASONIC[SETTINGS_BLOCK_LEN] = {0x03, 0x00, 0x00, 0x01, 0x17, 0x80, 0x02, 0x20, 0x00, 0xD0, 0x03,
                                                      0, 0, 0, 0, 0, 0, 0};
/* Example from docs/ble_protocol.md: Bluetooth mode, A and B = shutter, IR codes kept as in EXAMPLE. */
static const uint8_t SELFIE[SETTINGS_BLOCK_LEN] = {0x03, 0x01, 0x02, 0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0x00,
                                                   0x01, 0x32, 0, 0, 0, 0x03, 0x00};

static settings_t parsed(const uint8_t *b) {
    settings_t s;
    memset(&s, 0, sizeof(s));
    CHECK(settings_parse(b, SETTINGS_BLOCK_LEN, &s) == NULL);
    return s;
}

static const char *parse_mod(int at, uint8_t v) {
    uint8_t b[SETTINGS_BLOCK_LEN];
    settings_t s;
    memcpy(b, EXAMPLE, sizeof(b));
    b[at] = v;
    return settings_parse(b, sizeof(b), &s);
}

static void test_defaults(void) {
    settings_t s;
    settings_defaults(&s);
    CHECK(!s.a.assigned && !s.b.assigned);
    CHECK(s.mode == MODE_IR && s.key_a == HID_KEY_NEXT && s.key_b == HID_KEY_PREV);
}

static void test_parse_and_serialize(void) {
    settings_t s = parsed(EXAMPLE);
    CHECK(s.a.assigned && s.a.protocol == IRP_NEC && s.a.address == 0x32 && s.a.command == 0x02);
    CHECK(s.b.assigned && s.b.address == 0x32 && s.b.command == 0x03);
    uint8_t out[SETTINGS_BLOCK_LEN];
    settings_serialize(&s, out);
    CHECK(memcmp(out, EXAMPLE, sizeof(out)) == 0);

    CHECK(s.mode == MODE_IR && s.key_a == HID_KEY_NEXT && s.key_b == HID_KEY_PREV);

    s = parsed(SELFIE);
    CHECK(s.mode == MODE_BLE && s.key_a == HID_KEY_SHUTTER && s.key_b == HID_KEY_SHUTTER);
    CHECK(s.a.assigned && s.a.command == 0x02 && s.b.command == 0x03); /* IR codes survive the Bluetooth mode */
    settings_serialize(&s, out);
    CHECK(memcmp(out, SELFIE, sizeof(out)) == 0);

    s = parsed(PANASONIC);
    CHECK(s.a.assigned && s.a.protocol == IRP_KASEIKYO && s.a.address == 0x00200280 && s.a.command == 0x03D0);
    CHECK(!s.b.assigned);
    settings_serialize(&s, out);
    CHECK(memcmp(out, PANASONIC, sizeof(out)) == 0);
}

static void test_validation(void) {
    settings_t s, before;
    settings_defaults(&s);
    before = s;
    CHECK(settings_parse(EXAMPLE, 15, &s) != NULL); /* a v2 block */
    CHECK(settings_parse(EXAMPLE, 17, &s) != NULL);
    CHECK(memcmp(&s, &before, sizeof(s)) == 0); /* rejected: output untouched */
    CHECK(parse_mod(0, 2) != NULL);             /* block v2 */
    CHECK(parse_mod(1, 1) == NULL);             /* mode Bluetooth */
    CHECK(parse_mod(1, 2) != NULL);             /* mode 2: not defined */
    CHECK(parse_mod(2, 2) == NULL);             /* key A = shutter */
    CHECK(parse_mod(2, 5) == NULL);             /* key A = iPhone video (fw 0.7.0) */
    CHECK(parse_mod(2, 6) == NULL);             /* key A = Enter (fw 0.7.0) */
    CHECK(parse_mod(2, 7) == NULL);             /* key A = not used (fw 0.7.0) */
    CHECK(parse_mod(2, 8) != NULL);             /* key 8: not defined */
    CHECK(parse_mod(3, 9) != NULL);             /* key B 9 (spec scenario "Неизвестная клавиша") */
    CHECK(parse_mod(4, 0x21) != NULL);          /* flags bit 5 */
    CHECK(parse_mod(4, 0x1D) != NULL);          /* protocol 14: not defined */
    CHECK(parse_mod(4, 0x1B) == NULL);          /* protocol 13 = Pioneer */
    CHECK(parse_mod(6, 0x01) != NULL);          /* NEC address 0x132: wider than 8 bits */
    CHECK(parse_mod(10, 0x01) != NULL);         /* NEC command 0x102: wider than 8 bits */
    CHECK(parse_mod(11, 0x03) == NULL);         /* B = NECext: 16-bit address and command */
    /* not assigned: address and command are not checked, the protocol is */
    uint8_t b[SETTINGS_BLOCK_LEN];
    memcpy(b, EXAMPLE, sizeof(b));
    b[11] = 0x00;
    b[13] = 0x12;
    CHECK(settings_parse(b, sizeof(b), &s) == NULL && !s.b.assigned);
    b[11] = 0x1E; /* protocol 15, not assigned */
    CHECK(settings_parse(b, sizeof(b), &s) != NULL);
    /* Kaseikyo: address up to 26 bits, command up to 10 */
    memcpy(b, PANASONIC, sizeof(b));
    b[8] = 0x04; /* address 0x04200280: 27 bits */
    CHECK(settings_parse(b, sizeof(b), &s) != NULL);
    memcpy(b, PANASONIC, sizeof(b));
    b[10] = 0x07; /* command 0x07D0: 11 bits */
    CHECK(settings_parse(b, sizeof(b), &s) != NULL);
}

static void test_crc(void) { CHECK(settings_crc16((const uint8_t *)"123456789", 9) == 0x29B1); }

static void test_record(void) {
    settings_t s = parsed(PANASONIC), out;
    uint8_t rec[SETTINGS_RECORD_LEN], erased[SETTINGS_RECORD_LEN], torn[SETTINGS_RECORD_LEN];
    memset(erased, 0xFF, sizeof(erased));
    memset(&out, 0, sizeof(out));

    CHECK(!settings_record_unpack(erased, &out) && !out.a.assigned && !out.b.assigned);

    settings_record_pack(&s, rec);
    CHECK(memcmp(rec, PANASONIC, SETTINGS_BLOCK_LEN) == 0);
    uint16_t c = settings_crc16(rec, SETTINGS_BLOCK_LEN);
    CHECK(rec[SETTINGS_BLOCK_LEN] == (uint8_t)c && rec[SETTINGS_BLOCK_LEN + 1] == (uint8_t)(c >> 8));
    CHECK(settings_record_unpack(rec, &out) && out.a.address == s.a.address && out.a.command == s.a.command &&
          out.a.protocol == IRP_KASEIKYO);

    memcpy(torn, rec, sizeof(torn)); /* interrupted write: tail still erased */
    memset(torn + 8, 0xFF, sizeof(torn) - 8);
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);

    memcpy(torn, rec, sizeof(torn)); /* one bit flipped */
    torn[3] ^= 0x01;
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);

    memcpy(torn, rec, sizeof(torn)); /* matching CRC, another block version */
    torn[0] = 2;
    c = settings_crc16(torn, SETTINGS_BLOCK_LEN);
    torn[SETTINGS_BLOCK_LEN] = (uint8_t)c;
    torn[SETTINGS_BLOCK_LEN + 1] = (uint8_t)(c >> 8);
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);

    /* A v2 record left by firmware 0.5.x (spec "Обновление со старой прошивки"): 15-byte block + CRC, then
     * erased flash. Read as damaged: IR mode, no codes. */
    static const uint8_t V2[15] = {0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0x00, 0x01, 0x32, 0, 0, 0, 0x03, 0x00};
    memset(torn, 0xFF, sizeof(torn));
    memcpy(torn, V2, sizeof(V2));
    c = settings_crc16(V2, sizeof(V2));
    torn[15] = (uint8_t)c;
    torn[16] = (uint8_t)(c >> 8);
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned && out.mode == MODE_IR && out.key_a == HID_KEY_NEXT);
}

int main(void) {
    test_defaults();
    test_parse_and_serialize();
    test_validation();
    test_crc();
    test_record();
    if (fails) return 1;
    printf("test_settings: ok\n");
    return 0;
}
