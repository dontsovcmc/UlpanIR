/* Host tests for the A/B slot record and the bootloader / confirm decisions (src/slot.h). */
#include "slot.h"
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

#define CODE  0x0B00206Fu /* first word of build/ulpanir/remote.bin: j handle_reset */
#define CJ    0x0000A0B1u /* c.j forward */
#define EMPTY 0xFFFFFFFFu

static void rec(uint8_t active, uint8_t trial, uint8_t out[SLOT_RECORD_LEN]) { slot_record_pack(active, trial, out); }

static void test_addresses(void) {
    CHECK(slot_addr(SLOT_A) == 0x04000 && slot_addr(SLOT_B) == 0x38000);
    CHECK(SLOT_A_ADDR + SLOT_SIZE == SLOT_B_ADDR);
    CHECK(SLOT_B_ADDR + SLOT_SIZE <= 0x70000); /* code flash ends where DataFlash starts */
    CHECK(slot_other(SLOT_A) == SLOT_B && slot_other(SLOT_B) == SLOT_A);
    CHECK(slot_of_addr(0x04000) == SLOT_A && slot_of_addr(0x37FFF) == SLOT_A);
    CHECK(slot_of_addr(0x38000) == SLOT_B);
}

static void test_record_roundtrip(void) {
    uint8_t r[SLOT_RECORD_LEN], a = 9, t = 9;
    rec(SLOT_B, SLOT_NONE, r);
    CHECK(slot_record_unpack(r, &a, &t) && a == SLOT_B && t == SLOT_NONE);
    rec(SLOT_A, SLOT_B, r);
    CHECK(slot_record_unpack(r, &a, &t) && a == SLOT_A && t == SLOT_B);
}

static void test_record_damaged(void) {
    uint8_t r[SLOT_RECORD_LEN], a, t;
    memset(r, 0xFF, sizeof(r)); /* erased DataFlash */
    CHECK(!slot_record_unpack(r, &a, &t));
    rec(SLOT_A, SLOT_NONE, r);
    r[2] = SLOT_B; /* CRC no longer matches */
    CHECK(!slot_record_unpack(r, &a, &t));
    rec(2, SLOT_NONE, r); /* CRC fine, slot value is not */
    CHECK(!slot_record_unpack(r, &a, &t));
}

static void test_looks_valid(void) {
    CHECK(slot_looks_valid(CODE));
    CHECK(slot_looks_valid(CJ));
    CHECK(!slot_looks_valid(EMPTY));
    CHECK(!slot_looks_valid(0));
}

/* Clean chip after `make flash-isp`: no record, only slot A has code -> A, nothing written. */
static void test_boot_clean_chip(void) {
    uint8_t r[SLOT_RECORD_LEN];
    memset(r, 0xFF, sizeof(r));
    slot_boot_t d = slot_boot_decide(r, CODE, EMPTY);
    CHECK(d.run == SLOT_A && !d.rewrite);
}

/* Damaged record and slot A erased (B was the one confirmed): B. */
static void test_boot_damaged_record_only_b(void) {
    uint8_t r[SLOT_RECORD_LEN];
    memset(r, 0x00, sizeof(r));
    slot_boot_t d = slot_boot_decide(r, EMPTY, CODE);
    CHECK(d.run == SLOT_B && !d.rewrite);
}

static void test_boot_normal(void) {
    uint8_t r[SLOT_RECORD_LEN];
    rec(SLOT_B, SLOT_NONE, r);
    slot_boot_t d = slot_boot_decide(r, CODE, CODE);
    CHECK(d.run == SLOT_B && !d.rewrite && d.fallback == SLOT_B);
}

/* Flashed by cable after an update to B: the full image erased B's first block, the record still says B -> A runs
 * (and confirms itself). */
static void test_boot_active_erased_by_cable(void) {
    uint8_t r[SLOT_RECORD_LEN];
    rec(SLOT_B, SLOT_NONE, r);
    slot_boot_t d = slot_boot_decide(r, CODE, EMPTY);
    CHECK(d.run == SLOT_A && !d.rewrite);
}

/* Trial: run the new slot once, and clear the trial before jumping. */
static void test_boot_trial(void) {
    uint8_t r[SLOT_RECORD_LEN], a, t;
    rec(SLOT_A, SLOT_B, r);
    slot_boot_t d = slot_boot_decide(r, CODE, CODE);
    CHECK(d.run == SLOT_B && d.rewrite);
    CHECK(d.fallback == SLOT_A); /* clearing the trial failed: stay on A, do not run B */
    CHECK(slot_record_unpack(d.record, &a, &t) && a == SLOT_A && t == SLOT_NONE);
}

/* New image hung before confirming: the next start sees {A, none} and runs A again (rollback). */
static void test_boot_rollback_without_confirm(void) {
    uint8_t r[SLOT_RECORD_LEN];
    rec(SLOT_A, SLOT_B, r);
    slot_boot_t first = slot_boot_decide(r, CODE, CODE);
    slot_boot_t second = slot_boot_decide(first.record, CODE, CODE);
    CHECK(first.run == SLOT_B);
    CHECK(second.run == SLOT_A && !second.rewrite);
}

/* Trial slot without code (should not happen after the SHA-256 check): stay on active, clear the trial. */
static void test_boot_trial_empty(void) {
    uint8_t r[SLOT_RECORD_LEN];
    rec(SLOT_A, SLOT_B, r);
    slot_boot_t d = slot_boot_decide(r, CODE, EMPTY);
    CHECK(d.run == SLOT_A && d.rewrite);
}

static void test_confirm(void) {
    uint8_t r[SLOT_RECORD_LEN], out[SLOT_RECORD_LEN], a, t;
    /* new slot B started after a trial: confirm it */
    rec(SLOT_A, SLOT_NONE, r);
    CHECK(slot_confirm(r, SLOT_B, out));
    CHECK(slot_record_unpack(out, &a, &t) && a == SLOT_B && t == SLOT_NONE);
    /* already confirmed: nothing to write */
    rec(SLOT_B, SLOT_NONE, r);
    CHECK(!slot_confirm(r, SLOT_B, out));
    /* clean chip, A: write the first record */
    memset(r, 0xFF, sizeof(r));
    CHECK(slot_confirm(r, SLOT_A, out));
    CHECK(slot_record_unpack(out, &a, &t) && a == SLOT_A && t == SLOT_NONE);
}

/* Full cycle: A active -> OTA stages B -> boot runs B -> B confirms -> boot runs B from now on. */
static void test_full_update_cycle(void) {
    uint8_t r[SLOT_RECORD_LEN], out[SLOT_RECORD_LEN];
    rec(SLOT_A, SLOT_B, r);
    slot_boot_t d = slot_boot_decide(r, CODE, CODE);
    CHECK(d.run == SLOT_B);
    CHECK(slot_confirm(d.record, SLOT_B, out));
    slot_boot_t next = slot_boot_decide(out, CODE, CODE);
    CHECK(next.run == SLOT_B && !next.rewrite);
}

int main(void) {
    test_addresses();
    test_record_roundtrip();
    test_record_damaged();
    test_looks_valid();
    test_boot_clean_chip();
    test_boot_damaged_record_only_b();
    test_boot_normal();
    test_boot_active_erased_by_cable();
    test_boot_trial();
    test_boot_rollback_without_confirm();
    test_boot_trial_empty();
    test_confirm();
    test_full_update_cycle();
    printf("test_slot: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
