/* Host tests for the settings block v2 and the flash record (one copy + CRC) (docs/ble_protocol.md). */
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

/* Example from docs/ble_protocol.md: A = NEC 0x32/0x02, B = NEC 0x32/0x03. */
static const uint8_t EXAMPLE[SETTINGS_BLOCK_LEN] = {0x02, 0x01, 0x32, 0, 0, 0, 0x02, 0x00, 0x01, 0x32, 0, 0, 0, 0x03, 0x00};
/* Panasonic TV power as in Flipper-IRDB: Kaseikyo (11), address 80 02 20 00, command D0 03; B not assigned. */
static const uint8_t PANASONIC[SETTINGS_BLOCK_LEN] = {0x02, 0x17, 0x80, 0x02, 0x20, 0x00, 0xD0, 0x03, 0, 0, 0, 0, 0, 0, 0};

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
}

static void test_parse_and_serialize(void) {
    settings_t s = parsed(EXAMPLE);
    CHECK(s.a.assigned && s.a.protocol == IRP_NEC && s.a.address == 0x32 && s.a.command == 0x02);
    CHECK(s.b.assigned && s.b.address == 0x32 && s.b.command == 0x03);
    uint8_t out[SETTINGS_BLOCK_LEN];
    settings_serialize(&s, out);
    CHECK(memcmp(out, EXAMPLE, sizeof(out)) == 0);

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
    CHECK(settings_parse(EXAMPLE, 14, &s) != NULL);
    CHECK(settings_parse(EXAMPLE, 16, &s) != NULL);
    CHECK(memcmp(&s, &before, sizeof(s)) == 0); /* rejected: output untouched */
    CHECK(parse_mod(0, 1) != NULL);             /* block v1 */
    CHECK(parse_mod(1, 0x21) != NULL);          /* flags bit 5 */
    CHECK(parse_mod(1, 0x1D) != NULL);          /* protocol 14: not defined */
    CHECK(parse_mod(1, 0x1B) == NULL);          /* protocol 13 = Pioneer */
    CHECK(parse_mod(3, 0x01) != NULL);          /* NEC address 0x132: wider than 8 bits */
    CHECK(parse_mod(7, 0x01) != NULL);          /* NEC command 0x102: wider than 8 bits */
    CHECK(parse_mod(8, 0x03) == NULL);          /* B = NECext: 16-bit address and command */
    /* not assigned: address and command are not checked, the protocol is */
    uint8_t b[SETTINGS_BLOCK_LEN];
    memcpy(b, EXAMPLE, sizeof(b));
    b[8] = 0x00;
    b[10] = 0x12;
    CHECK(settings_parse(b, sizeof(b), &s) == NULL && !s.b.assigned);
    b[8] = 0x1E; /* protocol 15, not assigned */
    CHECK(settings_parse(b, sizeof(b), &s) != NULL);
    /* Kaseikyo: address up to 26 bits, command up to 10 */
    memcpy(b, PANASONIC, sizeof(b));
    b[5] = 0x04; /* address 0x04200280: 27 bits */
    CHECK(settings_parse(b, sizeof(b), &s) != NULL);
    memcpy(b, PANASONIC, sizeof(b));
    b[7] = 0x07; /* command 0x07D0: 11 bits */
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
    CHECK(rec[15] == (uint8_t)c && rec[16] == (uint8_t)(c >> 8));
    CHECK(settings_record_unpack(rec, &out) && out.a.address == s.a.address && out.a.command == s.a.command &&
          out.a.protocol == IRP_KASEIKYO);

    memcpy(torn, rec, sizeof(torn)); /* interrupted write: tail still erased */
    memset(torn + 8, 0xFF, sizeof(torn) - 8);
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);

    memcpy(torn, rec, sizeof(torn)); /* one bit flipped */
    torn[3] ^= 0x01;
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);

    memcpy(torn, rec, sizeof(torn)); /* matching CRC, another block version (an old v1 record is just dropped) */
    torn[0] = 1;
    c = settings_crc16(torn, SETTINGS_BLOCK_LEN);
    torn[15] = (uint8_t)c;
    torn[16] = (uint8_t)(c >> 8);
    CHECK(!settings_record_unpack(torn, &out) && !out.a.assigned);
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
