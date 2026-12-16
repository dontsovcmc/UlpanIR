/* Buttons in the config mode (spec remote-config, «Кнопки в режиме настройки»). */
#include <stdio.h>
#include "config_buttons.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

typedef struct { int frames, repeats, nocode, flashes, presses_a, presses_b, stops, offs; } tally_t;

static void run(cfg_buttons_t *c, const settings_t *s, uint32_t *now, uint32_t ms, bool a, bool b, tally_t *t) {
    for (uint32_t i = 0; i < ms; i += 2, *now += 2) { /* polled every 2 ms, as ble_config.c does */
        cfg_event_t ev = cfg_buttons_tick(c, s, *now, a, b);
        if (ev.off) t->offs++;
        if (ev.stop) t->stops++;
        if (ev.press == BTN_A) t->presses_a++;
        if (ev.press == BTN_B) t->presses_b++;
        if (ev.out.kind == OUT_FRAME) t->frames++;
        if (ev.out.kind == OUT_REPEAT) t->repeats++;
        if (ev.out.kind == OUT_UNASSIGNED) t->nocode++;
        if (ev.out.kind == OUT_FLASH) t->flashes++;
    }
}

static settings_t ir_settings(void) {
    settings_t s;
    settings_defaults(&s);
    s.a = (button_code_t){true, IRP_NEC, 0x32, 0x02};
    return s;
}

static void test_held_from_entering_is_ignored(void) {
    cfg_buttons_t c; settings_t s = ir_settings(); uint32_t now = 1000; tally_t t = {0};
    cfg_buttons_init(&c, 20, 4000);
    run(&c, &s, &now, 6000, true, true, &t); /* still holding both after the 4 s that entered the mode */
    run(&c, &s, &now, 200, true, false, &t); /* one released, A still held */
    CHECK(t.offs == 0 && t.frames == 0 && t.presses_a == 0 && t.flashes == 0 && t.nocode == 0);
    run(&c, &s, &now, 200, false, false, &t);
    run(&c, &s, &now, 100, true, false, &t);
    CHECK(t.frames == 1 && t.presses_a == 1);
}

static void test_ir_press_sends_code_with_repeats(void) {
    cfg_buttons_t c; settings_t s = ir_settings(); uint32_t now = 0; tally_t t = {0};
    cfg_buttons_init(&c, 20, 4000);
    run(&c, &s, &now, 100, false, false, &t);
    run(&c, &s, &now, 500, true, false, &t); /* NEC: 108 ms period -> frame + 4 repeat codes */
    CHECK(t.frames == 1 && t.repeats >= 3 && t.repeats <= 5 && t.presses_a == 1);
    run(&c, &s, &now, 200, false, false, &t);
    run(&c, &s, &now, 500, false, true, &t); /* B has no code: one double flash per press, no IR, held or not */
    CHECK(t.presses_b == 1 && t.nocode == 1 && t.flashes == 0);
}

static void test_ble_press_only_flashes_once(void) {
    cfg_buttons_t c; settings_t s = ir_settings(); uint32_t now = 0; tally_t t = {0};
    s.mode = MODE_BLE;
    cfg_buttons_init(&c, 20, 4000);
    run(&c, &s, &now, 100, false, false, &t);
    run(&c, &s, &now, 1000, true, false, &t); /* held 1 s: still one flash, no IR */
    CHECK(t.flashes == 1 && t.nocode == 0 && t.frames == 0 && t.repeats == 0 && t.presses_a == 1);
}

static void test_both_4s_switch_off(void) {
    cfg_buttons_t c; settings_t s = ir_settings(); uint32_t now = 0; tally_t t = {0};
    cfg_buttons_init(&c, 20, 4000);
    run(&c, &s, &now, 100, false, false, &t);
    run(&c, &s, &now, 3000, true, true, &t);
    run(&c, &s, &now, 200, false, false, &t);
    CHECK(t.offs == 0 && t.frames == 0); /* 3 s: nothing, no IR */
    run(&c, &s, &now, 4100, true, true, &t);
    CHECK(t.offs == 1 && t.frames == 0);
}

static void test_second_button_stops_frame(void) {
    cfg_buttons_t c; settings_t s = ir_settings(); uint32_t now = 0; tally_t t = {0};
    cfg_buttons_init(&c, 20, 4000);
    run(&c, &s, &now, 100, false, false, &t);
    run(&c, &s, &now, 150, true, false, &t);
    run(&c, &s, &now, 500, true, true, &t);
    CHECK(t.frames == 1 && t.stops == 1 && t.repeats <= 1);
}

int main(void) {
    test_held_from_entering_is_ignored();
    test_ir_press_sends_code_with_repeats();
    test_ble_press_only_flashes_once();
    test_both_4s_switch_off();
    test_second_button_stops_frame();
    if (fails) return 1;
    printf("test_config_buttons: ok\n");
    return 0;
}
