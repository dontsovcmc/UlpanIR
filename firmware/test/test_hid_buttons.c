/* Host tests for the buttons of the Bluetooth mode (openspec add-ble-hid-modes, spec "Одно нажатие — одна клавиша"). */
#include "hid_buttons.h"
#include <stdio.h>

static int fails;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
            fails++;                                                \
        }                                                           \
    } while (0)

static const hid_buttons_cfg_t CFG = {.debounce_ms = 20, .chord_ms = 80, .config_hold_ms = 4000};

/* Runs t0..t1 every ms with the given buttons; counts events, remembers the first one and when. */
typedef struct { int a, b, config; uint32_t first_at; } counts_t;
static void run(hid_buttons_t *h, uint32_t t0, uint32_t t1, bool a, bool b, counts_t *c) {
    for (uint32_t t = t0; t < t1; t++) {
        hb_event_t e = hid_buttons_tick(h, t, a, b);
        if (e != HB_NONE && !c->a && !c->b && !c->config) c->first_at = t;
        c->a += e == HB_A;
        c->b += e == HB_B;
        c->config += e == HB_CONFIG;
    }
}

static void test_held_gives_one_event(void) {
    hid_buttons_t h;
    counts_t c = {0};
    hid_buttons_init(&h, &CFG, 0, false, false);
    run(&h, 0, 100, false, false, &c);
    run(&h, 100, 3100, true, false, &c); /* spec "Кнопку держат": 3 s */
    CHECK(c.a == 1 && c.b == 0 && c.config == 0);
    CHECK(c.first_at >= 100 + 20 + 80 && c.first_at <= 100 + 20 + 80 + 1); /* debounce + chord: within 0.3 s */
    run(&h, 3100, 3200, false, false, &c);
    run(&h, 3200, 3400, false, true, &c);
    CHECK(c.a == 1 && c.b == 1);
    CHECK(hid_buttons_busy(&h));
    run(&h, 3400, 3500, false, false, &c);
    CHECK(!hid_buttons_busy(&h));
}

static void test_wake_press(void) {
    /* the press that powered the remote: down at start, already debounced */
    hid_buttons_t h;
    counts_t c = {0};
    hid_buttons_init(&h, &CFG, 0, true, false);
    run(&h, 0, 60, true, false, &c);
    run(&h, 60, 200, false, false, &c); /* a short tap: released at 60 ms, before the chord time */
    CHECK(c.a == 1 && c.first_at == 60 + 20); /* given on the debounced release */

    hid_buttons_init(&h, &CFG, 0, false, true);
    c = (counts_t){0};
    run(&h, 0, 150, false, true, &c);
    CHECK(c.b == 1 && c.first_at == 80);
}

static void test_both_gives_no_key(void) {
    hid_buttons_t h;
    counts_t c = {0};
    hid_buttons_init(&h, &CFG, 0, false, false);
    run(&h, 0, 30, true, false, &c);  /* A first ... */
    run(&h, 30, 2000, true, true, &c); /* ... B 30 ms later: within the chord, no key */
    run(&h, 2000, 2050, false, true, &c); /* A released first, B still down: no B either */
    run(&h, 2050, 2200, false, false, &c);
    CHECK(c.a == 0 && c.b == 0 && c.config == 0); /* spec "Обе кнопки": released before 4 s */
}

static void test_both_4s_config_once(void) {
    hid_buttons_t h;
    counts_t c = {0};
    hid_buttons_init(&h, &CFG, 0, true, true);
    run(&h, 0, 9000, true, true, &c);
    CHECK(c.config == 1 && c.a == 0 && c.b == 0);
    CHECK(c.first_at == 4000);
}

static void test_bounce(void) {
    hid_buttons_t h;
    counts_t c = {0};
    hid_buttons_init(&h, &CFG, 0, false, false);
    for (uint32_t t = 0; t < 15; t++) run(&h, t, t + 1, t % 2, false, &c); /* contact bounce */
    run(&h, 15, 300, true, false, &c);
    CHECK(c.a == 1);
}

int main(void) {
    test_held_gives_one_event();
    test_wake_press();
    test_both_gives_no_key();
    test_both_4s_config_once();
    test_bounce();
    if (fails) return 1;
    printf("test_hid_buttons: ok\n");
    return 0;
}
