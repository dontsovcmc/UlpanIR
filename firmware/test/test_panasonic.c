/* Host unit tests for the Panasonic 48-bit encoder (no hardware). Build: make -C firmware test */
#include <stdio.h>
#include "panasonic.h"
#include "ir_encode.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

#define UNIT 864 /* 432 us in half-microseconds */

static void test_bytes_tv_power(void) {
    /* Panasonic Viera power: 0x4004 0100 BCBD (Tasmota docs, TX65FXW784) */
    uint8_t b[6];
    panasonic_bytes(0x0100, 0xBC, b);
    CHECK(b[0] == 0x40 && b[1] == 0x04 && b[2] == 0x01 && b[3] == 0x00 && b[4] == 0xBC && b[5] == 0xBD);
}

static void test_frame_layout(void) {
    nec_frame_t f;
    CHECK(panasonic_encode(0x0100, 0xBC, &f) == 0);
    CHECK(f.count == 99);
    CHECK(f.half_us[0] == 8 * UNIT && f.half_us[1] == 4 * UNIT);
    /* first byte 0x40 = 0100 0000, MSB first: 0 1 0 0 0 0 0 0 */
    const int bits0[8] = {0, 1, 0, 0, 0, 0, 0, 0};
    for (int i = 0; i < 8; i++) {
        CHECK(f.half_us[2 + 2 * i] == UNIT);
        CHECK(f.half_us[3 + 2 * i] == (bits0[i] ? 3 * UNIT : UNIT));
    }
    CHECK(f.half_us[98] == UNIT); /* stop mark */
}

static void test_total_duration_fits_the_period(void) {
    nec_frame_t f;
    panasonic_encode(0xFFFF, 0xFF, &f); /* all ones except vendor: the longest frame */
    uint32_t half = 0;
    for (int i = 0; i < f.count; i++) half += f.half_us[i];
    CHECK(half / 2 < 100000); /* below the shortest repeat period (100 ms) */
}

static void test_null(void) { CHECK(panasonic_encode(0, 0, NULL) == -1); }

static void test_ir_encode_by_protocol(void) {
    nec_frame_t f, g;
    button_code_t nec = {true, IRP_NEC, 0x32, 0x02}, ext = {true, IRP_NECEXT, 0x1234, 0x03}, kas = {true, IRP_KASEIKYO, 0x0100, 0xBC};
    CHECK(ir_encode(&nec, &f) == nec_encode(0x32, 0x02, false, &g) && f.count == g.count);
    CHECK(ir_encode(&ext, &f) == nec_encode(0x1234, 0x03, true, &g));
    CHECK(ir_encode(&kas, &f) == panasonic_encode(0x0100, 0xBC, &g) && f.count == 99);
}

int main(void) {
    test_ir_encode_by_protocol();
    test_bytes_tv_power();
    test_frame_layout();
    test_total_duration_fits_the_period();
    test_null();
    if (fails) return 1;
    printf("all panasonic tests passed\n");
    return 0;
}
