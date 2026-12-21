// Erase, write and verify CH5xx (CH592) flash over RVSWD with a handshake at every step. Included by
// port/funprog_glue.c after the funprog headers (it uses their static MCFReadReg32/MCFWriteReg32).
//
// Why not funprog's ch5xx_write_flash_using_microblob: its RAM blob (ch32fun misc/attic/.../ch5xx_write_block.asm)
// takes words through DMDATA0 without a handshake — the programmer writes the next word before the blob has cleared
// DMDATA0 for the previous one, and at a page end the blob clears DMDATA0 before writing the next address there.
// It only works while the programmer is slower than the chip; at the original S2 bit timing on the S3 whole words
// and pages got lost (21.12.2026). And funprog's ch5xx_verify_data reads DMDATA0 before its program has finished.
//
// Here:
//  - a page goes into the chip RAM by the debug module's autoexec (each DMDATA0 write runs `sw s1,0(s0); addi s0,4`);
//    afterwards abstractcs must show no error and s0 must have moved by exactly the page size, else the page is sent
//    again;
//  - stand/tools/ch5xx_loader/loader.S (in RAM) then checks the page by CRC32, programs it and reads it back through
//    the flash controller; the stand starts it, waits for its ebreak and writes nothing to the chip meanwhile.
//    A damaged page in RAM is sent again; a page that differs in flash is erased alone (256 B) and written again;
//  - erase is the same RAM code without data;
//  - verify: loader.S computes CRC32 of the written range reading flash through the memory bus (not through the flash
//    controller the page check used); the stand compares it with the CRC32 of the image. One number over the link,
//    read twice.
#pragma once

#include <esp_timer.h>

#include "port/ch5xx_loader_bin.h"

#define LDR_CODE 0x20000000u  // loader.S is linked here
#define LDR_BUF 0x20000400u   // one page of data
#define LDR_PAGE 256u
#define LDR_FLASH_DATA 0x40001800u  // R32_FLASH_DATA
#define LDR_TRIES 3

// DMI registers not named in funprog_rvswdio.h
#define LDR_DMSTATUS_ALLHALTED (1u << 9)
#define LDR_DMSTATUS_ALLRESUMEACK (1u << 17)
#define LDR_ABS_BUSY (1u << 12)
#define LDR_ABS_CMDERR (7u << 8)

// Abstract commands (RISC-V debug spec 0.13: aarsize=2 (32 bit), postexec bit 18, transfer bit 17, write bit 16)
#define LDR_REG_WRITE(regno) (0x00230000u | (regno))  // DATA0 -> reg
#define LDR_REG_READ(regno) (0x00220000u | (regno))   // reg -> DATA0
#define LDR_X(n) (0x1000u + (n))
#define LDR_CSR_DCSR 0x7b0u
#define LDR_CSR_DPC 0x7b1u
#define LDR_CSR_MSTATUS 0x300u

#define LDR_PB_STORE 0x0411c004u  // c.sw s1,0(s0); c.addi s0,4
#define LDR_PB_EBREAK 0x00100073u

static int ldr_loaded;      // loader.S is in the chip RAM in this session
static int ldr_flash_open;  // the flash controller is open for writing
// Repeats in this session (damaged transfers that were caught), shown by the stand after writing.
static unsigned ldr_n_abs, ldr_n_reg, ldr_n_ram, ldr_n_crc, ldr_n_page, ldr_n_run;
static uint32_t ldr_first_bad_page, ldr_bad_at, ldr_bad_word;  // first page that differed after programming
// a2, a4, a5 as last set in the hart (loader.S keeps them): set again only when they change.
static uint32_t ldr_reg_cache[3];
static int ldr_reg_cached;


// Where it failed, for "нет ответа чипа (...)" (fp_why).
static int ldr_fail(const char *format, ...) {
  char b[200];
  va_list a;
  va_start(a, format);
  vsnprintf(b, sizeof b, format, a);
  va_end(a);
  fp_dbg("%s", b);
  return -1;
}
#define LDR_FAIL ldr_fail

// Wait until the last abstract command is done; 0 — done without error.
static uint32_t ldr_last_cs;  // abstractcs of the last failed wait, for the failure text
static uint32_t ldr_last_status, ldr_last_dpc;  // DMSTATUS when the run was taken as finished; where it stopped

static int ldr_wait_abs(void) {
  for (int i = 0; i < 1000; i++) {
    uint32_t cs = 0;
    if (MCFReadReg32(&st, DMABSTRACTCS, &cs)) continue;
    ldr_last_cs = cs;
    if (cs & LDR_ABS_BUSY) continue;
    if (cs & LDR_ABS_CMDERR) {
      MCFWriteReg32(&st, DMABSTRACTCS, LDR_ABS_CMDERR);  // W1C
      ldr_n_abs++;
      return -1;
    }
    return 0;
  }
  return -2;
}

// A register read; repeated on a command error (a damaged RVSWD transfer is answered with cmderr).
// The value is read twice and must be the same: parity does not catch an even number of damaged bits.
static int ldr_get_reg(uint32_t regno, uint32_t *value) {
  for (int t = 0; t < LDR_TRIES; t++) {
    MCFWriteReg32(&st, DMCOMMAND, LDR_REG_READ(regno));
    if (ldr_wait_abs()) continue;
    uint32_t a = 0, b = 1;
    if (MCFReadReg32(&st, BDMDATA0, &a) || MCFReadReg32(&st, BDMDATA0, &b) || a != b) {
      ldr_n_reg++;
      continue;
    }
    *value = a;
    return 0;
  }
  return -1;
}

// A register write, read back and compared: a damaged transfer can also write a wrong value without any error.
static int ldr_set_reg(uint32_t regno, uint32_t value) {
  for (int t = 0; t < LDR_TRIES; t++) {
    MCFWriteReg32(&st, BDMDATA0, value);
    MCFWriteReg32(&st, DMCOMMAND, LDR_REG_WRITE(regno));
    if (ldr_wait_abs()) continue;
    // mstatus and dcsr have fixed fields: they do not read back as written
    if (regno == LDR_CSR_MSTATUS || regno == LDR_CSR_DCSR) return 0;
    uint32_t back = ~value;
    if (ldr_get_reg(regno, &back) == 0 && back == value) return 0;
    ldr_n_reg++;
  }
  return -1;
}

// a2, a4, a5 are set again only when they change (loader.S keeps them).
static int ldr_set_cached(int k, uint32_t regno, uint32_t value) {
  if (ldr_reg_cached & (1 << k) && ldr_reg_cache[k] == value) return 0;
  ldr_reg_cached &= ~(1 << k);
  if (ldr_set_reg(regno, value)) return -1;
  ldr_reg_cache[k] = value;
  ldr_reg_cached |= 1 << k;
  return 0;
}

// funprog caches what it put into the program buffer and registers: after us it must load its own again.
static void ldr_forget_funprog_state(void) {
  st.statetag = STTAG("XXXX");
  st.currentstateval = -1;
}

// n words into the chip RAM at addr; 0 — all of them arrived (no command error, s0 moved by 4*n).
static int ldr_write_ram_once(uint32_t addr, const uint32_t *w, uint32_t n) {
  MCFWriteReg32(&st, DMABSTRACTAUTO, 0);
  MCFWriteReg32(&st, DMPROGBUF0, LDR_PB_STORE);
  MCFWriteReg32(&st, DMPROGBUF1, LDR_PB_EBREAK);
  ldr_forget_funprog_state();
  if (ldr_set_reg(LDR_X(8), addr)) return -1;
  MCFWriteReg32(&st, BDMDATA0, w[0]);
  MCFWriteReg32(&st, DMCOMMAND, 0x00271000u | LDR_X(9));  // DATA0 -> s1, then the program buffer
  if (ldr_wait_abs()) return -1;
  MCFWriteReg32(&st, DMABSTRACTAUTO, 1);  // every DATA0 write repeats the command
  for (uint32_t i = 1; i < n; i++) MCFWriteReg32(&st, BDMDATA0, w[i]);
  MCFWriteReg32(&st, DMABSTRACTAUTO, 0);
  if (ldr_wait_abs()) return -1;
  uint32_t s0 = 0;
  if (ldr_get_reg(LDR_X(8), &s0)) return -1;
  return s0 == addr + 4 * n ? 0 : -1;
}

static int ldr_write_ram(uint32_t addr, const uint32_t *w, uint32_t n) {
  for (int t = 0; t < LDR_TRIES; t++) {
    if (ldr_write_ram_once(addr, w, n) == 0) return 0;
    ldr_n_ram++;
  }
  return -1;
}

// Load loader.S and prepare the hart: no interrupts, ebreak returns to debug mode.
static int ldr_load(void) {
  if (ldr_loaded) return 0;
  ldr_reg_cached = 0;
  ldr_n_abs = ldr_n_reg = ldr_n_ram = ldr_n_crc = ldr_n_page = ldr_n_run = 0;
  ldr_forget_funprog_state();
  if (ldr_set_reg(LDR_CSR_MSTATUS, 0)) return LDR_FAIL("ldr: mstatus");
  if (ldr_set_reg(LDR_CSR_DCSR, 0x000090c3u)) return LDR_FAIL("ldr: dcsr");  // ebreakm/ebreaku, as the microblob
  uint32_t words = sizeof ch5xx_loader_bin / 4;
  if (ldr_write_ram(LDR_CODE, ch5xx_loader_bin, words)) return LDR_FAIL("ldr: код в ОЗУ");
  ldr_loaded = 1;
  return 0;
}

// loader.S in RAM and the flash open for writing.
static int ldr_begin(void) {
  if (ldr_load()) return -1;
  if (!ldr_flash_open) {
    ldr_forget_funprog_state();
    ch5xx_flash_open(&st, 0xe0);
    ldr_forget_funprog_state();
    ldr_flash_open = 1;
  }
  return 0;
}

// Flash back to reading (memory bus), as funprog does after its operations.
static void ldr_close_flash(void) {
  if (!ldr_flash_open) return;
  ldr_forget_funprog_state();
  ch5xx_flash_close(&st);
  ldr_forget_funprog_state();
  ldr_flash_open = 0;
}

static void ldr_end(void) {
  ldr_close_flash();
  ldr_loaded = 0;
}

// Run loader.S once and wait for its ebreak; 0 — finished, its a0 in *out; negative — the debug link failed.
static int ldr_run_once(uint32_t flash_addr, uint8_t cmd, uint32_t words, uint32_t crc, uint32_t timeout_ms,
                        uint32_t *out) {
  if (ldr_set_reg(LDR_X(10), flash_addr)) return -10;
  if (ldr_set_cached(0, LDR_X(12), cmd) || ldr_set_cached(1, LDR_X(14), words) || ldr_set_cached(2, LDR_X(15), crc))
    return -11;
  if (ldr_set_reg(LDR_CSR_DPC, LDR_CODE)) return -12;
  MCFWriteReg32(&st, DMCONTROL, 0x40000001);  // resumereq
  // First the hart must acknowledge the resume (else "halted" below would be the old halt), then halt on ebreak.
  int64_t t0 = esp_timer_get_time();
  uint32_t want = LDR_DMSTATUS_ALLRESUMEACK;
  for (;;) {
    esp_rom_delay_us(100);  // the chip works for milliseconds: no need to ask it all the time
    uint32_t s = 0;
    // a damaged read is not taken: reserved bits 31..23 are 0, version (3..0) is 2, authenticated (7) is 1
    if (MCFReadReg32(&st, DMSTATUS, &s) == 0 && (s & 0xff80008fu) == 0x82u && (s & want)) {
      ldr_last_status = s;
      if (want == LDR_DMSTATUS_ALLHALTED) break;
      want = LDR_DMSTATUS_ALLHALTED;
      if (s & LDR_DMSTATUS_ALLHALTED) break;
    }
    if (esp_timer_get_time() - t0 > (int64_t)timeout_ms * 1000) {
      MCFWriteReg32(&st, DMCONTROL, 0x80000001);  // haltreq: do not leave it running
      MCFWriteReg32(&st, DMCONTROL, 0x00000001);
      return -2;
    }
  }
  MCFWriteReg32(&st, DMCONTROL, 0x00000001);
  // It must have stopped on one of loader.S's ebreaks, not where it was started.
  uint32_t dpc = 0, a0 = 1;
  if (ldr_get_reg(LDR_CSR_DPC, &dpc)) return -5;
  if (ldr_get_reg(LDR_X(10), &a0)) return -6;
  ldr_last_dpc = dpc;
  if (dpc <= LDR_CODE || dpc >= LDR_CODE + sizeof ch5xx_loader_bin) return -4;
  *out = a0;
  return 0;
}

// Link errors are repeated: running an erase, a page program or a CRC again is harmless (same command, same data).
// 0 — loader.S finished, its a0 in *out; negative — the debug link failed every time.
static int ldr_run_raw(uint32_t flash_addr, uint8_t cmd, uint32_t words, uint32_t crc, uint32_t timeout_ms,
                       uint32_t *out) {
  int r = -1;
  for (int t = 0; t < LDR_TRIES; t++) {
    r = ldr_run_once(flash_addr, cmd, words, crc, timeout_ms, out);
    if (r == 0) return 0;
    ldr_n_run++;
  }
  return r;
}

// For erase and program: loader.S's answer (0 done, 1 flash busy, 2 RAM page damaged, 3 flash differs) or negative.
static int ldr_run(uint32_t flash_addr, uint8_t cmd, uint32_t words, uint32_t crc, uint32_t timeout_ms) {
  uint32_t a0 = 1;
  int r = ldr_run_raw(flash_addr, cmd, words, crc, timeout_ms, &a0);
  return r ? r : (int)a0;
}

// Erase [addr, addr+len): 64K blocks where aligned, else 4K, else 256 B — as funprog's CH5xxErase.
static int ldr_erase(uint32_t addr, uint32_t len) {
  if (ldr_begin()) return -1;
  uint32_t a = addr & ~(LDR_PAGE - 1), end = addr + len;
  while (a < end) {
    uint32_t left = end - a, size;
    uint8_t cmd;
    if (!(a & 0xFFFF) && left >= 0x10000) {
      size = 0x10000;
      cmd = 0xd8;
    } else if (!(a & 0xFFF) && left >= 0x1000) {
      size = 0x1000;
      cmd = 0x20;
    } else {
      size = LDR_PAGE;
      cmd = 0x81;
    }
    int r = ldr_run(a, cmd, 0, 0, 3000);
    if (r)
      return LDR_FAIL("ldr: стирание 0x%05lx cmd 0x%02x: %d cs=0x%08lx dmstatus=0x%08lx dpc=0x%08lx", (unsigned long)a,
                      cmd, r, (unsigned long)ldr_last_cs, (unsigned long)ldr_last_status, (unsigned long)ldr_last_dpc);
    a += size;
  }
  return 0;
}

static uint32_t ldr_crc32(const uint8_t *p, uint32_t n) {  // zlib
  uint32_t c = 0xFFFFFFFFu;
  while (n--) {
    c ^= *p++;
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
  }
  return ~c;
}

// Program whole pages (addr and len multiples of 256) into erased flash.
static int ldr_write(uint32_t addr, const uint8_t *data, uint32_t len) {
  if ((addr | len) & (LDR_PAGE - 1)) return -1;
  if (ldr_begin()) return -1;
  uint32_t page[LDR_PAGE / 4];
  for (uint32_t off = 0; off < len; off += LDR_PAGE) {
    uint32_t a = addr + off;
    memcpy(page, data + off, LDR_PAGE);
    uint32_t crc = ldr_crc32(data + off, LDR_PAGE);
    int r = -1, sent = 0;
    for (int t = 0; t < 2 * LDR_TRIES && r != 0; t++) {
      if (!sent) {
        if (ldr_write_ram(LDR_BUF, page, LDR_PAGE / 4)) {
          r = -7;
          continue;
        }
        sent = 1;
      }
      r = ldr_run(a, 0x02, LDR_PAGE / 4, crc, 200);
      if (r == 2) sent = 0, ldr_n_crc++;  // the page got damaged on the way into RAM: send it again
      if (r == 3 && !ldr_n_page++) {
        ldr_first_bad_page = a;
        ldr_get_reg(LDR_X(11), &ldr_bad_at);
        ldr_get_reg(LDR_X(9), &ldr_bad_word);
      }
      if (r == 3 && ldr_run(a, 0x81, 0, 0, 500) != 0) r = -3;  // differs in flash: erase this page alone
    }
    if (r)
      return LDR_FAIL("ldr: запись 0x%05lx: %d cs=0x%08lx dmstatus=0x%08lx dpc=0x%08lx", (unsigned long)a, r,
                      (unsigned long)ldr_last_cs, (unsigned long)ldr_last_status, (unsigned long)ldr_last_dpc);
  }
  // Caught and repeated damaged transfers, for the stand's answer: many of them mean bad wires.
  if (ldr_n_abs || ldr_n_reg || ldr_n_ram || ldr_n_crc || ldr_n_page || ldr_n_run)
    fp_dbg("повторы: cmderr %u, рег %u, ОЗУ %u, crc %u, flash %u (0x%05lx+%lu: %08lx), запуск %u", ldr_n_abs,
           ldr_n_reg, ldr_n_ram, ldr_n_crc, ldr_n_page, (unsigned long)ldr_first_bad_page,
           (unsigned long)(ldr_bad_at - LDR_BUF), (unsigned long)ldr_bad_word, ldr_n_run);
  return 0;
}

// CRC32 of len bytes of memory from addr, computed by the chip (flash read through the memory bus).
static int ldr_crc_mem(uint32_t addr, uint32_t len, uint32_t *crc) {
  if (ldr_load()) return -1;
  ldr_close_flash();
  return ldr_run_raw(addr, 0, 0, len, 10000, crc);  // loader.S returns the CRC in a0
}

// 0 — flash equals data; -1 — differs; -2 — could not check.
static int ldr_verify(uint32_t addr, const uint8_t *data, uint32_t len) {
  uint32_t crc = 0;
  if (ldr_crc_mem(addr, len, &crc)) {
    LDR_FAIL("ldr: CRC 0x%05lx+%lu не посчитан", (unsigned long)addr, (unsigned long)len);
    return -2;
  }
  uint32_t want = ldr_crc32(data, len);
  if (crc == want) return 0;
  LDR_FAIL("ldr: CRC 0x%05lx+%lu: %08lx вместо %08lx", (unsigned long)addr, (unsigned long)len, (unsigned long)crc,
           (unsigned long)want);
  return -1;
}
