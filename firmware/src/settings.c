#include "settings.h"
#include <string.h>

#define FLAG_ASSIGNED 0x01
#define PROTO_SHIFT   1 /* flags bits 1..4: protocol number (ir_protocol_t) */
#define PROTO_MASK    0x0F
#define FLAGS_USED    (FLAG_ASSIGNED | (PROTO_MASK << PROTO_SHIFT))

#define OFF_MODE  1
#define OFF_KEY_A 2
#define OFF_KEY_B 3
#define OFF_A     4
#define OFF_B     (OFF_A + SETTINGS_BUTTON_LEN)

void settings_defaults(settings_t *s) {
    memset(s, 0, sizeof(*s));
    s->mode = MODE_IR;
    s->key_a = HID_KEY_NEXT;
    s->key_b = HID_KEY_PREV;
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}
static void wr32(uint8_t *p, uint32_t v) {
    wr16(p, (uint16_t)v);
    wr16(p + 2, (uint16_t)(v >> 16));
}

static bool fits(uint32_t v, unsigned bits) { return bits >= 32 || (v >> bits) == 0; }

/* Button record: flags u8, address u32, command u16. */
static const char *check_button(const uint8_t *p) {
    if (p[0] & ~FLAGS_USED) return "unknown flag bits";
    const ir_protocol_info_t *info = ir_protocol((p[0] >> PROTO_SHIFT) & PROTO_MASK);
    if (!info) return "unknown protocol";
    if (!(p[0] & FLAG_ASSIGNED)) return NULL; /* not assigned: address and command are not checked */
    if (!fits(rd32(p + 1), info->address_bits)) return "address wider than the protocol";
    if (!fits(rd16(p + 5), info->command_bits)) return "command wider than the protocol";
    return NULL;
}

static button_code_t decode_button(const uint8_t *p) {
    button_code_t b = {(p[0] & FLAG_ASSIGNED) != 0, (ir_protocol_t)((p[0] >> PROTO_SHIFT) & PROTO_MASK), rd32(p + 1),
                       rd16(p + 5)};
    return b;
}

static void encode_button(const button_code_t *b, uint8_t *p) {
    p[0] = (uint8_t)((b->assigned ? FLAG_ASSIGNED : 0) | ((unsigned)b->protocol & PROTO_MASK) << PROTO_SHIFT);
    wr32(p + 1, b->address);
    wr16(p + 5, b->command);
}

const char *settings_parse(const uint8_t *buf, size_t len, settings_t *out) {
    if (len != SETTINGS_BLOCK_LEN) return "block length is not 18";
    if (buf[0] != SETTINGS_VERSION) return "block version is not 3";
    if (buf[OFF_MODE] >= MODE_COUNT) return "unknown mode";
    if (buf[OFF_KEY_A] >= HID_KEY_COUNT || buf[OFF_KEY_B] >= HID_KEY_COUNT) return "unknown key";
    const char *err = check_button(buf + OFF_A);
    if (!err) err = check_button(buf + OFF_B);
    if (err) return err;
    out->mode = (remote_mode_t)buf[OFF_MODE];
    out->key_a = (hid_key_t)buf[OFF_KEY_A];
    out->key_b = (hid_key_t)buf[OFF_KEY_B];
    out->a = decode_button(buf + OFF_A);
    out->b = decode_button(buf + OFF_B);
    return NULL;
}

void settings_serialize(const settings_t *s, uint8_t out[SETTINGS_BLOCK_LEN]) {
    out[0] = SETTINGS_VERSION;
    out[OFF_MODE] = (uint8_t)s->mode;
    out[OFF_KEY_A] = (uint8_t)s->key_a;
    out[OFF_KEY_B] = (uint8_t)s->key_b;
    encode_button(&s->a, out + OFF_A);
    encode_button(&s->b, out + OFF_B);
}

uint16_t settings_crc16(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFF;
    while (len--) {
        crc ^= (uint16_t)(*data++ << 8);
        for (int i = 0; i < 8; i++) crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

void settings_record_pack(const settings_t *s, uint8_t out[SETTINGS_RECORD_LEN]) {
    settings_serialize(s, out);
    wr16(out + SETTINGS_BLOCK_LEN, settings_crc16(out, SETTINGS_BLOCK_LEN));
}

bool settings_record_unpack(const uint8_t in[SETTINGS_RECORD_LEN], settings_t *out) {
    if (settings_crc16(in, SETTINGS_BLOCK_LEN) == rd16(in + SETTINGS_BLOCK_LEN) &&
        settings_parse(in, SETTINGS_BLOCK_LEN, out) == NULL)
        return true;
    settings_defaults(out);
    return false;
}
