/* Host tests for src/pocket.c: when the pocket firmware goes to sleep, and its fixed codes. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "pocket.h"

#ifndef POCKET_BAD
#define NEVER UINT32_MAX

/* Ticks from..to with fixed buttons; the first tick that says "sleep", or NEVER. */
static uint32_t run(pocket_t *p, uint32_t from, uint32_t to, bool a, bool b) {
    for (uint32_t t = from; t <= to; t++)
        if (pocket_tick(p, t, a, b)) return t;
    return NEVER;
}

static pocket_t fresh(void) {
    pocket_t p;
    pocket_init(&p, 20, 3000);
    return p;
}

static void short_press_no_sleep(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 499, true, false) == NEVER);
    assert(run(&p, 500, 5000, false, false) == NEVER);
}

static void single_hold_sleeps_at_3000(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 2999, true, false) == NEVER);
    assert(run(&p, 3000, 3000, true, false) == 3000);
}

static void b_hold_sleeps_too(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 2999, false, true) == NEVER);
    assert(run(&p, 3000, 3000, false, true) == 3000);
}

static void release_bounce_keeps_count(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 1999, true, false) == NEVER);
    assert(run(&p, 2000, 2009, false, false) == NEVER); /* 10 ms: a bounce, not a release */
    assert(run(&p, 2010, 5000, true, false) == 3000);
}

static void real_release_restarts_count(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 1999, true, false) == NEVER);
    assert(run(&p, 2000, 2099, false, false) == NEVER);
    assert(run(&p, 2100, 9000, true, false) == 5100);
}

static void taps_never_sleep(void) {
    pocket_t p = fresh();
    uint32_t t = 0;
    for (int i = 0; i < 20; i++, t += 300) {
        assert(run(&p, t, t + 199, true, false) == NEVER);
        assert(run(&p, t + 200, t + 299, false, false) == NEVER);
    }
}

static void both_sleep_after_debounce(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 100, true, true) == 20);
}

static void second_button_during_hold(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 1999, true, false) == NEVER);
    assert(run(&p, 2000, 2999, true, true) == 2020);
}

static void both_bounce_no_sleep(void) {
    pocket_t p = fresh();
    assert(run(&p, 0, 999, true, false) == NEVER);
    assert(run(&p, 1000, 1009, true, true) == NEVER); /* B touched for 10 ms */
    assert(run(&p, 1010, 2999, true, false) == NEVER);
    assert(run(&p, 3000, 3000, true, false) == 3000);
}

static void codes_are_optoma_classic(void) {
    settings_t s;
    assert(pocket_settings(&s) == NULL);
    assert(s.mode == MODE_IR);
    assert(s.a.assigned && s.a.protocol == IRP_NEC && s.a.address == 0x32 && s.a.command == 0x81);
    assert(s.b.assigned && s.b.protocol == IRP_NEC && s.b.address == 0x32 && s.b.command == 0x8A);
}

int main(void) {
    short_press_no_sleep();
    single_hold_sleeps_at_3000();
    b_hold_sleeps_too();
    release_bounce_keeps_count();
    real_release_restarts_count();
    taps_never_sleep();
    both_sleep_after_debounce();
    second_button_during_hold();
    both_bounce_no_sleep();
    codes_are_optoma_classic();
    printf("test_pocket: ok\n");
    return 0;
}
#else
/* Built with -DPOCKET_A_ADDRESS=0x1FF: wider than the 8-bit NEC address. */
static void bad_code_unassigns(void) {
    settings_t s;
    assert(pocket_settings(&s) != NULL);
    assert(!s.a.assigned && !s.b.assigned);
}

int main(void) {
    bad_code_unassigns();
    printf("test_pocket_bad: ok\n");
    return 0;
}
#endif
