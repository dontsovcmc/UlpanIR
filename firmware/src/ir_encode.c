#include "ir_encode.h"
#include "ir_protocols.h"

#define US(x) ((uint32_t)((x) * 2)) /* microseconds -> half-microseconds */

/* Pulse-distance codes: every bit is a mark of the same length, the space tells 0 from 1. */
typedef struct { uint32_t lead_mark, lead_space, bit_mark, zero_space, one_space, stop_mark; } pd_t;

static const pd_t PD_NEC = {US(9000), US(4500), US(562.5), US(562.5), US(1687.5), US(562.5)};
static const pd_t PD_SAMSUNG = {US(4500), US(4500), US(550), US(550), US(1650), US(550)};
static const pd_t PD_KASEIKYO = {US(3456), US(1728), US(432), US(432), US(1296), US(432)};
static const pd_t PD_RCA = {US(4000), US(4000), US(500), US(1000), US(2000), US(500)};
static const pd_t PD_PIONEER = {US(8500), US(4225), US(500), US(500), US(1500), US(500)};

/* nbits of v, least significant bit first (the order of every pulse-distance code here, as in Flipper). */
static void pd_bits(ir_frame_t *f, const pd_t *t, uint64_t v, unsigned nbits) {
    ir_frame_add(f, true, t->lead_mark);
    ir_frame_add(f, false, t->lead_space);
    for (unsigned i = 0; i < nbits; i++) {
        ir_frame_add(f, true, t->bit_mark);
        ir_frame_add(f, false, ((v >> i) & 1) ? t->one_space : t->zero_space);
    }
    ir_frame_add(f, true, t->stop_mark);
}

static uint64_t bytes_le(const uint8_t *b, unsigned n) {
    uint64_t v = 0;
    for (unsigned i = 0; i < n; i++) v |= (uint64_t)b[i] << (8 * i);
    return v;
}

/* Manchester bit: first half at level first_mark, second half the other level. */
static void manchester(ir_frame_t *f, bool first_mark, uint32_t half) {
    ir_frame_add(f, first_mark, half);
    ir_frame_add(f, !first_mark, half);
}

static void rc5(ir_frame_t *f, const button_code_t *c, bool toggle, bool x) {
    const uint32_t u = US(889);
    unsigned bits[14], n = 0;
    bits[n++] = 1;
    bits[n++] = x ? !((c->command >> 6) & 1) : 1; /* RC5X: second start bit is inverted command bit 6 */
    bits[n++] = toggle;
    for (int i = 4; i >= 0; i--) bits[n++] = (c->address >> i) & 1;
    for (int i = 5; i >= 0; i--) bits[n++] = (c->command >> i) & 1;
    for (unsigned i = 0; i < n; i++) manchester(f, !bits[i], u); /* RC5: 1 = space then mark */
}

static void rc6(ir_frame_t *f, const button_code_t *c, bool toggle) {
    const uint32_t u = US(444);
    ir_frame_add(f, true, US(2666));
    ir_frame_add(f, false, US(889));
    manchester(f, true, u); /* start bit 1; RC6: 1 = mark then space */
    for (int i = 0; i < 3; i++) manchester(f, false, u); /* mode 0 */
    manchester(f, toggle, 2 * u);                       /* toggle bit: double length */
    for (int i = 7; i >= 0; i--) manchester(f, (c->address >> i) & 1, u);
    for (int i = 7; i >= 0; i--) manchester(f, (c->command >> i) & 1, u);
}

/* Sony: pulse width, 7 command bits then the address, least significant bit first, no stop mark. */
static void sirc(ir_frame_t *f, const button_code_t *c, unsigned address_bits) {
    uint32_t v = (c->command & 0x7Fu) | (c->address << 7);
    ir_frame_add(f, true, US(2400));
    ir_frame_add(f, false, US(600));
    for (unsigned i = 0; i < 7 + address_bits; i++) {
        ir_frame_add(f, true, ((v >> i) & 1) ? US(1200) : US(600));
        ir_frame_add(f, false, US(600));
    }
}

/* Kaseikyo as Flipper: address = id << 24 | vendor << 8 | genre1 << 4 | genre2, command 10 bits. */
static void kaseikyo(ir_frame_t *f, const button_code_t *c) {
    uint16_t vendor = (uint16_t)(c->address >> 8);
    uint8_t d[6];
    d[0] = (uint8_t)vendor;
    d[1] = (uint8_t)(vendor >> 8);
    uint8_t vp = d[0] ^ d[1];
    vp = (vp & 0xF) ^ (vp >> 4);
    d[2] = (uint8_t)((vp & 0xF) | ((c->address >> 4) & 0xF) << 4);
    d[3] = (uint8_t)((c->address & 0xF) | (c->command & 0xF) << 4);
    d[4] = (uint8_t)(((c->address >> 24) & 3) << 6 | (c->command >> 4));
    d[5] = d[2] ^ d[3] ^ d[4];
    pd_bits(f, &PD_KASEIKYO, bytes_le(d, 6), 48);
}

int ir_encode(const button_code_t *c, bool toggle, ir_frame_t *out) {
    if (!c || !out) return -1;
    const ir_protocol_info_t *p = ir_protocol(c->protocol);
    if (!p) return -1;
    ir_frame_begin(out, p->carrier_hz);
    uint32_t a = c->address, cmd = c->command;
    switch (c->protocol) {
    case IRP_NEC: {
        uint8_t d[4] = {(uint8_t)a, (uint8_t)~a, (uint8_t)cmd, (uint8_t)~cmd};
        pd_bits(out, &PD_NEC, bytes_le(d, 4), 32);
        break;
    }
    case IRP_NECEXT: pd_bits(out, &PD_NEC, (a & 0xFFFFu) | (uint64_t)(cmd & 0xFFFFu) << 16, 32); break;
    case IRP_NEC42:
        pd_bits(out, &PD_NEC, (a & 0x1FFFu) | (uint64_t)(~a & 0x1FFFu) << 13 | (uint64_t)(cmd & 0xFFu) << 26 |
                                  (uint64_t)(~cmd & 0xFFu) << 34, 42);
        break;
    case IRP_NEC42EXT: pd_bits(out, &PD_NEC, (a & 0x3FFFFFFu) | (uint64_t)(cmd & 0xFFFFu) << 26, 42); break;
    case IRP_SAMSUNG32: {
        uint8_t d[4] = {(uint8_t)a, (uint8_t)a, (uint8_t)cmd, (uint8_t)~cmd};
        pd_bits(out, &PD_SAMSUNG, bytes_le(d, 4), 32);
        break;
    }
    case IRP_RC6: rc6(out, c, toggle); break;
    case IRP_RC5: rc5(out, c, toggle, false); break;
    case IRP_RC5X: rc5(out, c, toggle, true); break;
    case IRP_SIRC: sirc(out, c, 5); break;
    case IRP_SIRC15: sirc(out, c, 8); break;
    case IRP_SIRC20: sirc(out, c, 13); break;
    case IRP_KASEIKYO: kaseikyo(out, c); break;
    case IRP_RCA:
        pd_bits(out, &PD_RCA, (a & 0xFu) | (cmd & 0xFFu) << 4 | (~a & 0xFu) << 12 | (uint64_t)(~cmd & 0xFFu) << 16, 24);
        break;
    case IRP_PIONEER: {
        uint8_t d[4] = {(uint8_t)a, (uint8_t)~a, (uint8_t)cmd, (uint8_t)~cmd};
        pd_bits(out, &PD_PIONEER, bytes_le(d, 4), 32);
        break;
    }
    default: return -1;
    }
    return ir_frame_end(out);
}

int ir_encode_repeat(const button_code_t *c, ir_frame_t *out) {
    if (!c || !out) return -1;
    const ir_protocol_info_t *p = ir_protocol(c->protocol);
    if (!p || p->hold != HOLD_REPEAT_CODE) return -1;
    ir_frame_begin(out, p->carrier_hz);
    if (c->protocol == IRP_SAMSUNG32) { /* Flipper: 4.5 ms + 4.5 ms, then a "1" bit and a stop mark */
        ir_frame_add(out, true, US(4500));
        ir_frame_add(out, false, US(4500));
        ir_frame_add(out, true, US(550));
        ir_frame_add(out, false, US(1650));
        ir_frame_add(out, true, US(550));
    } else { /* NEC family: 9 ms, 2.25 ms, 562.5 us */
        ir_frame_add(out, true, US(9000));
        ir_frame_add(out, false, US(2250));
        ir_frame_add(out, true, US(562.5));
    }
    return ir_frame_end(out);
}
