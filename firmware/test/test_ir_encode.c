/* Host tests: every protocol's frame (docs/ir_protocols.md). Pulse-distance frames are decoded back to bits. */
#include "ir_encode.h"
#include "ir_protocols.h"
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

static ir_frame_t f;

static int enc(ir_protocol_t p, uint32_t a, uint16_t c, bool toggle) {
    button_code_t code = {true, p, a, c};
    return ir_encode(&code, toggle, &f);
}

/* Pulse-distance: bit i is 1 if the space after its mark is longer than threshold; least significant first. */
static uint64_t pd_decode(unsigned nbits, uint16_t threshold) {
    uint64_t v = 0;
    for (unsigned i = 0; i < nbits; i++)
        if (f.half_us[3 + 2 * i] > threshold) v |= (uint64_t)1 << i;
    return v;
}

static uint32_t total(void) {
    uint32_t t = 0;
    for (unsigned i = 0; i < f.count; i++) t += f.half_us[i];
    return t;
}

static void test_nec_family(void) {
    CHECK(enc(IRP_NEC, 0x32, 0x02, false) == 0);
    CHECK(f.carrier_hz == 38000 && f.count == 67 && f.half_us[0] == 18000 && f.half_us[1] == 9000);
    CHECK(pd_decode(32, 2000) == 0xFD02CD32u); /* 32 CD 02 FD */
    CHECK(f.half_us[66] == 1125);
    CHECK(enc(IRP_NECEXT, 0x1234, 0xFD02, false) == 0 && pd_decode(32, 2000) == 0xFD021234u);
    CHECK(enc(IRP_NEC42, 0x1ABC, 0x5A, false) == 0 && f.count == 87);
    CHECK(pd_decode(42, 2000) == (0x1ABCull | (uint64_t)(~0x1ABCu & 0x1FFF) << 13 | 0x5Aull << 26 | 0xA5ull << 34));
    CHECK(enc(IRP_NEC42EXT, 0x2ABCDEF, 0xBEEF, false) == 0 && pd_decode(42, 2000) == (0x2ABCDEFull | 0xBEEFull << 26));
    button_code_t nec = {true, IRP_NEC, 0x32, 0x02};
    CHECK(ir_encode_repeat(&nec, &f) == 0 && f.count == 3 && f.half_us[0] == 18000 && f.half_us[1] == 4500);
}

static void test_samsung(void) {
    CHECK(enc(IRP_SAMSUNG32, 0x07, 0x02, false) == 0 && f.half_us[0] == 9000 && f.half_us[1] == 9000);
    CHECK(pd_decode(32, 2000) == 0xFD020707u);
    button_code_t s = {true, IRP_SAMSUNG32, 7, 2};
    CHECK(ir_encode_repeat(&s, &f) == 0 && f.count == 5 && f.half_us[0] == 9000 && f.half_us[3] == 3300);
}

static void test_kaseikyo_panasonic_power(void) {
    /* Flipper-IRDB: address 80 02 20 00, command D0 03 = Tasmota 0x40040100BCBD (most significant bit first) */
    CHECK(enc(IRP_KASEIKYO, 0x00200280, 0x03D0, false) == 0);
    CHECK(f.carrier_hz == 36700 && f.count == 99 && f.half_us[0] == 6912 && f.half_us[1] == 3456);
    CHECK(pd_decode(48, 1500) == 0xBD3D00802002ull); /* 02 20 80 00 3D BD least significant first */
    button_code_t k = {true, IRP_KASEIKYO, 0x00200280, 0x03D0};
    CHECK(ir_encode_repeat(&k, &f) == -1); /* held: the full frame again */
}

static void test_rca_pioneer(void) {
    CHECK(enc(IRP_RCA, 0x0F, 0x54, false) == 0 && f.half_us[0] == 8000 && f.count == 2 + 48 + 1);
    CHECK(pd_decode(24, 3000) == (0xFull | 0x54ull << 4 | 0x0ull << 12 | 0xABull << 16));
    CHECK(enc(IRP_PIONEER, 0xA8, 0x1C, false) == 0 && f.carrier_hz == 40000 && pd_decode(32, 2000) == 0xE31C57A8u);
}

static void test_sirc(void) {
    /* Sony TV power: address 1, command 0x15; 7 command bits then the address, least significant first */
    CHECK(enc(IRP_SIRC, 0x01, 0x15, false) == 0 && f.carrier_hz == 40000 && f.count == 25);
    CHECK(f.half_us[0] == 4800 && f.half_us[1] == 1200);
    uint32_t v = 0;
    for (unsigned i = 0; i < 12; i++) if (f.half_us[2 + 2 * i] > 1800) v |= 1u << i;
    CHECK(v == (0x15u | 1u << 7));
    CHECK(enc(IRP_SIRC20, 0x1FFF, 0x7F, false) == 0 && f.count == 41);
}

static void test_rc5_rc6_toggle(void) {
    ir_frame_t t0;
    CHECK(enc(IRP_RC5, 0x00, 0x0C, false) == 0 && f.carrier_hz == 36000);
    CHECK(f.half_us[0] == 1778);                  /* leading space of S1 dropped: starts with its mark */
    CHECK(total() == 14 * 2 * 1778 - 2 * 1778);   /* minus leading space and trailing space (last bit 0) */
    t0 = f;
    CHECK(enc(IRP_RC5, 0x00, 0x0C, true) == 0);
    CHECK(t0.count != f.count || memcmp(t0.half_us, f.half_us, sizeof(f.half_us)) != 0);
    CHECK(enc(IRP_RC6, 0x00, 0x0C, false) == 0 && f.half_us[0] == 5332 && f.half_us[1] == 1778 && f.half_us[2] == 888);
    CHECK(total() == 5332 + 1778 + 20 * 2 * 888 + 2 * 1776);
    t0 = f;
    CHECK(enc(IRP_RC6, 0x00, 0x0C, true) == 0 && memcmp(t0.half_us, f.half_us, sizeof(f.half_us)) != 0);
}

/* While held a frame must end before the next one starts: worst case (all ones) against the period. */
static void test_every_frame_fits_its_period(void) {
    for (unsigned p = 0; p < IRP_COUNT; p++) {
        const ir_protocol_info_t *info = ir_protocol(p);
        uint32_t a = info->address_bits >= 32 ? 0xFFFFFFFFu : (1u << info->address_bits) - 1;
        uint16_t c = (uint16_t)((1u << info->command_bits) - 1);
        CHECK(enc((ir_protocol_t)p, a, c, false) == 0 && !f.overflow);
        CHECK(enc((ir_protocol_t)p, 0, 0, false) == 0);
        CHECK(enc((ir_protocol_t)p, a, c, false) == 0 && total() < (uint32_t)info->period_ms * 2000u);
        CHECK(info->period_ms > 0 && info->min_frames > 0 && info->carrier_hz >= 36000);
    }
    CHECK(ir_protocol(IRP_COUNT) == NULL);
    CHECK(strcmp(ir_protocol(IRP_KASEIKYO)->name, "Kaseikyo") == 0 && ir_protocol(IRP_RC5)->period_ms == 114);
    CHECK(enc((ir_protocol_t)IRP_COUNT, 0, 0, false) == -1);
}

int main(void) {
    test_nec_family();
    test_samsung();
    test_kaseikyo_panasonic_power();
    test_rca_pioneer();
    test_sirc();
    test_rc5_rc6_toggle();
    test_every_frame_fits_its_period();
    if (fails) return 1;
    printf("test_ir_encode: ok\n");
    return 0;
}
