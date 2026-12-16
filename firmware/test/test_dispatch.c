/* Host tests: button action + settings -> what to send (docs/ir_protocols.md, "Удержание кнопки"). */
#include "dispatch.h"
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

static const action_t PRESS_A = {ACT_SEND_FRAME, BTN_A}, HOLD_A = {ACT_SEND_REPEAT, BTN_A};
static const action_t PRESS_B = {ACT_SEND_FRAME, BTN_B}, HOLD_B = {ACT_SEND_REPEAT, BTN_B};

static settings_t two(ir_protocol_t pa, ir_protocol_t pb) {
    settings_t s;
    settings_defaults(&s);
    s.a = (button_code_t){true, pa, 0x32, 0x02};
    s.b = (button_code_t){true, pb, 0x01, 0x10};
    return s;
}

static void test_repeat_kind_by_protocol(void) {
    settings_t s = two(IRP_NEC, IRP_KASEIKYO);
    out_t o = dispatch_action(&s, PRESS_A);
    CHECK(o.kind == OUT_FRAME && o.new_press && o.code.address == 0x32 && o.code.protocol == IRP_NEC);
    o = dispatch_action(&s, HOLD_A);
    CHECK(o.kind == OUT_REPEAT && !o.new_press); /* NEC: repeat code */
    o = dispatch_action(&s, PRESS_B);
    CHECK(o.kind == OUT_FRAME && o.new_press);
    o = dispatch_action(&s, HOLD_B);
    CHECK(o.kind == OUT_FRAME && !o.new_press && o.code.protocol == IRP_KASEIKYO); /* full frame again */
    s = two(IRP_SAMSUNG32, IRP_RC5);
    CHECK(dispatch_action(&s, HOLD_A).kind == OUT_REPEAT);
    o = dispatch_action(&s, HOLD_B);
    CHECK(o.kind == OUT_FRAME && !o.new_press); /* RC5: same frame, same toggle */
}

static void test_cfg_from_protocols(void) {
    settings_t s = two(IRP_SIRC, IRP_KASEIKYO);
    remote_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    dispatch_remote_cfg(&s, &cfg);
    CHECK(cfg.period_ms[0] == 45 && cfg.min_frames[0] == 3);
    CHECK(cfg.period_ms[1] == 130 && cfg.min_frames[1] == 1);
    s = two(IRP_RCA, IRP_PIONEER);
    dispatch_remote_cfg(&s, &cfg);
    CHECK(cfg.period_ms[0] == IR_PERIOD_DEFAULT_MS && cfg.period_ms[0] == 100); /* no published period */
    CHECK(cfg.min_frames[1] == 2);
    s.a.assigned = false;
    dispatch_remote_cfg(&s, &cfg);
    CHECK(cfg.period_ms[0] == IR_PERIOD_DEFAULT_MS && cfg.min_frames[0] == 1);
}

static void test_unassigned_and_other_actions(void) {
    settings_t s = two(IRP_NEC, IRP_NEC);
    s.b.assigned = false;
    CHECK(dispatch_action(&s, PRESS_B).kind == OUT_UNASSIGNED);
    CHECK(dispatch_action(&s, HOLD_B).kind == OUT_NONE); /* double flash once per press, nothing while held */
    action_t none = {ACT_NONE, BTN_NONE}, stop = {ACT_STOP, BTN_NONE}, cfg = {ACT_CONFIG, BTN_NONE};
    CHECK(dispatch_action(&s, none).kind == OUT_NONE);
    CHECK(dispatch_action(&s, stop).kind == OUT_NONE);
    CHECK(dispatch_action(&s, cfg).kind == OUT_NONE);
}

int main(void) {
    test_repeat_kind_by_protocol();
    test_cfg_from_protocols();
    test_unassigned_and_other_actions();
    if (fails) return 1;
    printf("test_dispatch: ok\n");
    return 0;
}
