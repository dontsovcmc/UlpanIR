/* Host tests for receiving an image into the inactive slot (src/ota.c) on a simulated code flash:
 * erase sets 4 KB blocks to 0xFF, write can only clear bits (NOR), as on the chip. */
#include "ota.h"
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

#define FLASH_SIZE 0x70000
static uint8_t flash[FLASH_SIZE];
static int erase_calls, fail_erase, fail_write, bad_align;
/* Each word may be programmed once after an erase: on CH592 a second program of the same word (even 0xFFFFFFFF first,
 * then the value) left a bit unprogrammed — board v0.1, 15.12.2026, slot A first word 0x1244206F instead of 0x1240206F. */
static uint8_t programmed[FLASH_SIZE / 4];
static int double_writes, stuck_bit; /* stuck_bit: the next write leaves bit 18 of its first word set */

static int f_erase(uint32_t addr, uint32_t len) {
    erase_calls++;
    if (addr % OTA_BLOCK || len % OTA_BLOCK || addr + len > FLASH_SIZE) bad_align++;
    if (fail_erase) return 1;
    memset(flash + addr, 0xFF, len);
    memset(programmed + addr / 4, 0, len / 4);
    return 0;
}
static int f_write(uint32_t addr, const uint32_t *buf, uint32_t len) {
    if (addr % 4 || len % 4 || addr + len > FLASH_SIZE) bad_align++;
    if (fail_write) return 1;
    const uint8_t *b = (const uint8_t *)buf;
    for (uint32_t i = 0; i < len; i++) flash[addr + i] &= b[i];
    for (uint32_t i = 0; i < len / 4; i++) double_writes += programmed[addr / 4 + i]++ > 0;
    if (stuck_bit) {
        stuck_bit = 0;
        flash[addr + 2] |= 0x04;
    }
    return 0;
}
static void f_read(uint32_t addr, void *buf, uint32_t len) { memcpy(buf, flash + addr, len); }
static const ota_flash_t FL = {f_erase, f_write, f_read};

static uint8_t image[150001]; /* odd size: the last chunk is not a multiple of 4 */

static void reset_flash(void) {
    memset(flash, 0xA5, sizeof(flash)); /* old contents everywhere */
    erase_calls = fail_erase = fail_write = bad_align = 0;
    memset(programmed, 1, sizeof(programmed)); /* old contents: programmed until erased */
}

static void make_image(uint32_t size, uint8_t sha[SHA256_LEN]) {
    for (uint32_t i = 0; i < size; i++) image[i] = (uint8_t)(i * 31 + (i >> 8));
    image[0] = 0x6F; /* 6F 20 00 0B: `j handle_reset`, first word of build/ulpanir/remote-A.bin */
    image[1] = 0x20;
    image[2] = 0x00;
    image[3] = 0x0B;
    sha256_t s;
    sha256_init(&s);
    sha256_update(&s, image, size);
    sha256_final(&s, sha);
}

static const char *cmd_begin(ota_t *o, uint8_t slot, uint32_t size, const uint8_t sha[SHA256_LEN]) {
    uint8_t b[OTA_BEGIN_LEN], rec[SLOT_RECORD_LEN];
    bool staged;
    b[0] = OTA_CMD_BEGIN;
    b[1] = slot;
    for (int i = 0; i < 4; i++) b[2 + i] = (uint8_t)(size >> (8 * i));
    memcpy(b + 6, sha, SHA256_LEN);
    return ota_write(o, b, sizeof(b), rec, &staged);
}

static const char *cmd_data(ota_t *o, uint32_t off, const uint8_t *p, uint32_t n) {
    uint8_t b[OTA_DATA_HDR + 300], rec[SLOT_RECORD_LEN];
    bool staged;
    b[0] = OTA_CMD_DATA;
    for (int i = 0; i < 4; i++) b[1 + i] = (uint8_t)(off >> (8 * i));
    memcpy(b + OTA_DATA_HDR, p, n);
    return ota_write(o, b, OTA_DATA_HDR + n, rec, &staged);
}

static const char *cmd_end(ota_t *o, uint8_t rec[SLOT_RECORD_LEN], bool *staged) {
    uint8_t b = OTA_CMD_END;
    return ota_write(o, &b, 1, rec, staged);
}

/* Whole image in chunks of `chunk` bytes, as the page sends it (236). */
static const char *send_all(ota_t *o, uint32_t size, uint32_t chunk) {
    for (uint32_t off = 0; off < size; off += chunk) {
        uint32_t n = size - off < chunk ? size - off : chunk;
        const char *err = cmd_data(o, off, image + off, n);
        if (err) return err;
    }
    return NULL;
}

static void test_full_upload(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN], active, trial;
    uint32_t size = sizeof(image);
    make_image(size, sha);
    uint8_t slot_a_before[64];
    memcpy(slot_a_before, flash + SLOT_A_ADDR, sizeof(slot_a_before));

    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    bool staged = false;
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    CHECK(send_all(&o, size, 236) == NULL);
    CHECK(cmd_end(&o, rec, &staged) == NULL);
    CHECK(staged);
    CHECK(slot_record_unpack(rec, &active, &trial) && active == SLOT_A && trial == SLOT_B);
    CHECK(memcmp(flash + SLOT_B_ADDR, image, size) == 0);
    CHECK(memcmp(flash + SLOT_A_ADDR, slot_a_before, sizeof(slot_a_before)) == 0); /* running slot untouched */
    CHECK(flash[SLOT_B_ADDR + size] == 0xFF); /* rest of the last block erased, padding is 0xFF */
    CHECK(erase_calls == (int)((size + OTA_BLOCK - 1) / OTA_BLOCK));
    CHECK(bad_align == 0);
}

/* Running from B: the image goes to A. */
static void test_upload_from_b(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN], active, trial;
    make_image(5000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_B);
    bool staged = false;
    CHECK(cmd_begin(&o, SLOT_A, 5000, sha) == NULL);
    CHECK(send_all(&o, 5000, 236) == NULL);
    CHECK(cmd_end(&o, rec, &staged) == NULL && staged);
    CHECK(slot_record_unpack(rec, &active, &trial) && active == SLOT_B && trial == SLOT_A);
    CHECK(memcmp(flash + SLOT_A_ADDR, image, 5000) == 0);
}

static void test_begin_checks(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN] = {0};
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_A, 1000, sha) != NULL); /* the running slot */
    CHECK(cmd_begin(&o, 7, 1000, sha) != NULL);
    CHECK(cmd_begin(&o, SLOT_B, 0, sha) != NULL);
    CHECK(cmd_begin(&o, SLOT_B, 4, sha) != NULL); /* below OTA_SIZE_MIN */
    CHECK(cmd_begin(&o, SLOT_B, SLOT_SIZE + 1, sha) != NULL);
    CHECK(cmd_begin(&o, SLOT_B, SLOT_SIZE, sha) == NULL);
    uint8_t shortb[5] = {OTA_CMD_BEGIN, SLOT_B, 0, 1, 0}, rec[SLOT_RECORD_LEN];
    bool staged;
    CHECK(ota_write(&o, shortb, sizeof(shortb), rec, &staged) != NULL);
    CHECK(erase_calls == 0); /* begin itself erases nothing */
}

static void test_data_checks(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN];
    make_image(1000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_data(&o, 0, image, 236) != NULL);                /* no begin */
    CHECK(cmd_begin(&o, SLOT_B, 1000, sha) == NULL);
    CHECK(cmd_data(&o, 4, image + 4, 236) != NULL);            /* offset out of order */
    CHECK(cmd_data(&o, 0, image, 6) != NULL);                  /* not a multiple of 4 and not the last */
    CHECK(cmd_data(&o, 0, image, 244) != NULL);                /* longer than OTA_DATA_MAX */
    CHECK(cmd_data(&o, 0, image, 0) != NULL);                  /* no bytes */
    CHECK(cmd_data(&o, 0, image, 236) == NULL);
    CHECK(cmd_data(&o, 0, image, 236) != NULL);                /* repeated chunk */
    CHECK(cmd_data(&o, 236, image + 236, 236) == NULL);
    CHECK(cmd_data(&o, 472, image + 472, 236) == NULL);
    CHECK(cmd_data(&o, 708, image + 708, 236) == NULL);
    CHECK(cmd_data(&o, 944, image + 944, 60) != NULL);         /* past the size (1000) */
    CHECK(cmd_data(&o, 944, image + 944, 56) == NULL);         /* exactly to the end */
}

static void test_end_checks(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = true;
    make_image(1000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_end(&o, rec, &staged) != NULL && !staged);       /* no begin */
    CHECK(cmd_begin(&o, SLOT_B, 1000, sha) == NULL);
    CHECK(cmd_data(&o, 0, image, 236) == NULL);
    CHECK(cmd_end(&o, rec, &staged) != NULL && !staged);       /* image not complete */
}

/* Image damaged on the way: rejected, nothing staged, the slot's first block erased (not runnable). */
static void test_sha_mismatch(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = true;
    uint32_t size = 9000;
    make_image(size, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    image[5000] ^= 1;
    CHECK(send_all(&o, size, 236) == NULL);
    CHECK(cmd_end(&o, rec, &staged) != NULL && !staged);
    uint32_t first;
    memcpy(&first, flash + SLOT_B_ADDR, 4);
    CHECK(!slot_looks_valid(first));
    CHECK(cmd_end(&o, rec, &staged) != NULL);                  /* closed: a new begin is needed */
}

/* Link lost in the middle, the page starts again: a new begin restarts from 0 and the result is right. */
static void test_restart_after_interruption(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = false;
    uint32_t size = 20000;
    make_image(size, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    CHECK(send_all(&o, 9000, 236) == NULL);                    /* part of the image, then silence */
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    CHECK(send_all(&o, size, 236) == NULL);
    CHECK(cmd_end(&o, rec, &staged) == NULL && staged);
    CHECK(memcmp(flash + SLOT_B_ADDR, image, size) == 0);
}

static void test_flash_errors(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN];
    make_image(1000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_B, 1000, sha) == NULL);
    fail_erase = 1;
    CHECK(cmd_data(&o, 0, image, 236) != NULL);
    fail_erase = 0;
    CHECK(cmd_data(&o, 0, image, 236) != NULL);                /* closed after a flash error */
    CHECK(cmd_begin(&o, SLOT_B, 1000, sha) == NULL);
    fail_write = 1;
    CHECK(cmd_data(&o, 0, image, 236) != NULL);
}

static void test_unknown(void) {
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    uint8_t b = 0x7E, rec[SLOT_RECORD_LEN];
    bool staged;
    CHECK(ota_write(&o, &b, 1, rec, &staged) != NULL);
    CHECK(ota_write(&o, &b, 0, rec, &staged) != NULL);
}

/* The slot's first word stays erased until an accepted `end`: a broken-off or rejected upload never looks
 * like code to the bootloader, whatever happens to the slot record later. */
static void test_first_word_last(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = false;
    uint32_t size = 9000, first;
    make_image(size, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    CHECK(cmd_data(&o, 0, image, 2) != NULL);                  /* first chunk must carry the whole first word */
    CHECK(send_all(&o, 4000, 236) == NULL);                    /* broken off here */
    memcpy(&first, flash + SLOT_B_ADDR, 4);
    CHECK(first == 0xFFFFFFFFu && !slot_looks_valid(first));
    CHECK(memcmp(flash + SLOT_B_ADDR + 4, image + 4, 232) == 0); /* the rest is written */
    CHECK(cmd_begin(&o, SLOT_B, size, sha) == NULL);
    CHECK(send_all(&o, size, 236) == NULL);
    memcpy(&first, flash + SLOT_B_ADDR, 4);
    CHECK(first == 0xFFFFFFFFu);                               /* all data in, `end` not yet */
    CHECK(cmd_end(&o, rec, &staged) == NULL && staged);
    CHECK(memcmp(flash + SLOT_B_ADDR, image, size) == 0);      /* now the first word is there too */
    memcpy(&first, flash + SLOT_B_ADDR, 4);
    CHECK(slot_looks_valid(first));
}

/* Writing the first word at `end` fails: nothing staged. */
static void test_first_word_write_fails(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = true;
    make_image(1000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_A);
    CHECK(cmd_begin(&o, SLOT_B, 1000, sha) == NULL);
    CHECK(send_all(&o, 1000, 236) == NULL);
    fail_write = 1;
    CHECK(cmd_end(&o, rec, &staged) != NULL && !staged);
}

/* The first word reads back wrong after `end` writes it (a bit left unprogrammed): rejected, nothing staged, and the
 * slot is left unrunnable (its first block erased) — a wrong `j` there must never be started. */
static void test_first_word_reads_back_wrong(void) {
    reset_flash();
    uint8_t sha[SHA256_LEN], rec[SLOT_RECORD_LEN];
    bool staged = true;
    uint32_t first;
    make_image(1000, sha);
    ota_t o;
    ota_init(&o, &FL, SLOT_B);
    CHECK(cmd_begin(&o, SLOT_A, 1000, sha) == NULL);
    CHECK(send_all(&o, 1000, 236) == NULL);
    stuck_bit = 1;
    CHECK(cmd_end(&o, rec, &staged) != NULL && !staged);
    memcpy(&first, flash + SLOT_A_ADDR, 4);
    CHECK(first == 0xFFFFFFFFu);
}

int main(void) {
    test_first_word_reads_back_wrong();
    test_first_word_last();
    test_first_word_write_fails();
    test_full_upload();
    test_upload_from_b();
    test_begin_checks();
    test_data_checks();
    test_end_checks();
    test_sha_mismatch();
    test_restart_after_interruption();
    test_flash_errors();
    test_unknown();
    CHECK(double_writes == 0); /* no word of a slot is programmed twice without an erase */
    printf("test_ota: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
