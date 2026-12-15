#include "slot.h"
#include "settings.h" /* settings_crc16 */
#include <string.h>

#define REC_MARK    'S'
#define REC_VERSION 1

uint32_t slot_addr(uint8_t slot) { return slot == SLOT_B ? SLOT_B_ADDR : SLOT_A_ADDR; }

uint8_t slot_other(uint8_t slot) { return slot == SLOT_B ? SLOT_A : SLOT_B; }

uint8_t slot_of_addr(uint32_t addr) { return addr >= SLOT_B_ADDR ? SLOT_B : SLOT_A; }

void slot_record_pack(uint8_t active, uint8_t trial, uint8_t out[SLOT_RECORD_LEN]) {
    memset(out, 0, SLOT_RECORD_LEN);
    out[0] = REC_MARK;
    out[1] = REC_VERSION;
    out[2] = active;
    out[3] = trial;
    uint16_t crc = settings_crc16(out, 4);
    out[4] = (uint8_t)crc;
    out[5] = (uint8_t)(crc >> 8);
}

static bool slot_ok(uint8_t s) { return s == SLOT_A || s == SLOT_B; }

bool slot_record_unpack(const uint8_t in[SLOT_RECORD_LEN], uint8_t *active, uint8_t *trial) {
    if (in[0] != REC_MARK || in[1] != REC_VERSION) return false;
    if (settings_crc16(in, 4) != (uint16_t)(in[4] | (in[5] << 8))) return false;
    if (!slot_ok(in[2]) || !(slot_ok(in[3]) || in[3] == SLOT_NONE)) return false;
    *active = in[2];
    *trial = in[3];
    return true;
}

bool slot_looks_valid(uint32_t w) {
    if ((w & 0xFFFu) == 0x06Fu) return true;          /* JAL x0, offset  (j) */
    if ((w & 0xE003u) == 0xA001u) return true;        /* C.J (16-bit j) */
    return false;
}

slot_boot_t slot_boot_decide(const uint8_t rec[SLOT_RECORD_LEN], uint32_t first_a, uint32_t first_b) {
    slot_boot_t d = {.run = SLOT_A, .rewrite = false, .fallback = SLOT_A};
    bool valid[2] = {slot_looks_valid(first_a), slot_looks_valid(first_b)};
    uint8_t active, trial;
    if (!slot_record_unpack(rec, &active, &trial)) {
        /* Clean chip (only slot A flashed by cable) or a damaged record: A if it has code, else B.
         * The application writes a fresh record when it confirms itself. */
        d.run = valid[SLOT_A] || !valid[SLOT_B] ? SLOT_A : SLOT_B;
        d.fallback = d.run;
        return d;
    }
    uint8_t steady = valid[active] || !valid[slot_other(active)] ? active : slot_other(active);
    d.run = d.fallback = steady;
    if (trial != SLOT_NONE) {
        /* Clear the trial first: if the new image hangs before it confirms, the next start runs `active`.
         * If clearing fails, the trial is not run at all (fallback): it would be retried on every start. */
        d.rewrite = true;
        slot_record_pack(active, SLOT_NONE, d.record);
        if (trial != active && valid[trial]) d.run = trial;
    }
    return d;
}

bool slot_confirm(const uint8_t rec[SLOT_RECORD_LEN], uint8_t mine, uint8_t out[SLOT_RECORD_LEN]) {
    uint8_t active, trial;
    if (slot_record_unpack(rec, &active, &trial) && active == mine && trial == SLOT_NONE) return false;
    slot_record_pack(mine, SLOT_NONE, out);
    return true;
}
