// ch32fun funprog одной единицей трансляции (порядок include — vendor/.../funprog/README.md) и сеанс
// RVSWD на выводах SWCLK/SWDIO стенда.
#include "port/funprog_glue.h"

#include <driver/gpio.h>
#include <soc/gpio_sig_map.h>
#include <esp_cpu.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "pins.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-label"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#include "funprog_config.h"
#include "funprog_port.h"
#include "funprog_rvswdio.h"
#ifdef TARGET_S3
// S3: биты RVSWD — файл программатора ESP32-S2 без правок (vendor/esp32s2-cookbook/VERSION). Запрет прерываний
// на время посылки — как в его programmer.c.
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_struct.h>
#include <xtensa/xtruntime.h>
#define DisableISR() do { XTOS_SET_INTLEVEL(XCHAL_EXCM_LEVEL); portbenchmarkINTERRUPT_DISABLE(); } while (0)
#define EnableISR() do { portbenchmarkINTERRUPT_RESTORE(0); XTOS_SET_INTLEVEL(0); } while (0)
#include "port/bitbang_rvswdio_esp32s3.h"
#define RV_OUT_SET(m) REG_WRITE(GPIO_OUT_W1TS_REG, (m))
#define RV_OE_SET(m) REG_WRITE(GPIO_ENABLE_W1TS_REG, (m))
#define RV_OE_CLR(m) REG_WRITE(GPIO_ENABLE_W1TC_REG, (m))
#define RV_IN() REG_READ(GPIO_IN_REG)
#else
#include "port/bitbang_rvswd_c6.h"
#endif
#include "funprog_ch5xx.h"
#pragma GCC diagnostic pop

static struct SWIOState st;

#include "port/ch5xx_loader.h"

static char why_buf[200];

void fp_dbg(const char *format, ...) {
  va_list a;
  va_start(a, format);
  vsnprintf(why_buf, sizeof why_buf, format, a);
  va_end(a);
  size_t n = strlen(why_buf);
  while (n && (why_buf[n - 1] == '\n' || why_buf[n - 1] == '\r')) why_buf[--n] = 0;
}

const char *fp_why(void) { return why_buf; }

#define MASK_C (1u << PIN_SWCLK)
#define MASK_D (1u << PIN_SWDIO)

// Выход ноги — бит GPIO_OUT_REG, включение — бит GPIO_ENABLE_REG (выбор сигнала 128 в матрице GPIO).
static void route_gpio_out(int pin) { REG_WRITE(GPIO_FUNC0_OUT_SEL_CFG_REG + pin * 4, SIG_GPIO_OUT_IDX); }

static void float_pins(void) {
  RV_OE_CLR(MASK_C | MASK_D);
  gpio_config_t c = {
      .pin_bit_mask = (1ULL << PIN_SWCLK) | (1ULL << PIN_SWDIO),
      .mode = GPIO_MODE_INPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&c);
}

#ifndef RV_DRIVE
#define RV_DRIVE GPIO_DRIVE_CAP_1
#endif


static void session_pins(void) {
  float_pins();
  route_gpio_out(PIN_SWCLK);
  route_gpio_out(PIN_SWDIO);
  // Подтяжка SWDIO — только на время сеанса: вне него она подпитывала бы выключенный пульт (design §4).
  gpio_pullup_en((gpio_num_t)PIN_SWDIO);
  RV_OUT_SET(MASK_C | MASK_D);
  RV_OE_SET(MASK_C);
#ifdef TARGET_S3
  // как POWER_SETUP оригинала: ток выхода 1 (~10 мА) и подтяжка на обеих линиях — мягче фронты на проводах
  gpio_set_drive_capability((gpio_num_t)PIN_SWCLK, RV_DRIVE);
  gpio_set_drive_capability((gpio_num_t)PIN_SWDIO, RV_DRIVE);
  gpio_pullup_en((gpio_num_t)PIN_SWCLK);
  RV_OE_SET(MASK_D);  // как POWER_ON оригинала: SWDIO — выход с 1, посылка начинается с его спада
#endif
}

int fp_attach(uint8_t *family, uint8_t uid[8]) {
  session_pins();
  memset(&st, 0, sizeof st);
  st.pinmaskC = (int)MASK_C;
  st.pinmaskD = (int)MASK_D;
  ResetInternalProgrammingState(&st);
  ldr_loaded = 0;  // новый сеанс: в ОЗУ чипа уже его прошивка
  uint8_t reply[8];
  why_buf[0] = 0;
  int r = DetermineChipTypeAndSectorInfo(&st, reply);
  if (r) {
    // Ещё одно сырое чтение DMSTATUS: 0xffffffff и ошибка чётности — SWDIO никто не тянет вниз (нет питания или
    // провода), другое — чип отвечает, но не так, как ждёт funprog.
    char msg[sizeof why_buf];
    snprintf(msg, sizeof msg, "%s", why_buf);
    st.opmode = 2;
    ConfigureIOForRVSWD(&st);
    uint32_t v = 0;
    int rc = MCFReadReg32(&st, DMSTATUS, &v);
    int idle = !!(RV_IN() & MASK_D);
    snprintf(why_buf, sizeof why_buf, "r=%d; %.120s; DMSTATUS rc=%d 0x%08lx; SWDIO=%d", r, msg, rc, (unsigned long)v, idle);
    return r;
  }
  if (st.target_chip_type == CHIP_UNKNOWN) return -1;
#ifdef TARGET_S3
#ifndef RV_T1
#define RV_T1 4
#endif
  // Полутакт RVSWD. Оригинал для CH59x — SWD_T2 = 17, но у него задержка шла от записи в GPIO, а не от фронта на ноге.
  // С записью, дошедшей до ноги (bitbang_rvswdio_esp32s3.h), на плате v0.1 без ошибок и 17, и 8, и 4, и 2 (22.12.2026);
  // 4 — с запасом вдвое.
  st.t1coeff = RV_T1;
#endif
  *family = (uint8_t)st.target_chip_type;
  memset(uid, 0, 8);
  if (st.target_chip_type == CHIP_CH59x) return ch5xx_read_uuid(&st, uid);
  return 0;
}

// Стирание, запись и сверка — port/ch5xx_loader.h (подтверждение на каждом шаге), а не microblob и
// ch5xx_verify_data funprog: они полагаются на то, что программатор медленнее чипа.
int fp_erase(uint32_t addr, uint32_t len, int dataflash) {
  (void)dataflash;
  why_buf[0] = 0;  // DataFlash CH592 — те же адреса той же flash (0x70000…)
  return ldr_erase(addr, len);
}

int fp_write(uint32_t addr, const uint8_t *data, uint32_t len) {
  why_buf[0] = 0;
  return ldr_write(addr, data, len);
}

int fp_verify(uint32_t addr, const uint8_t *data, uint32_t len) {
  return ldr_verify(addr, data, len);
}

// HALT_MODE_REBOOT из minichlink.c (DefaultHaltMode): остановить, перезапустить, отпустить ядро.
void fp_reset(void) {
  ldr_end();
  MCFWriteReg32(&st, DMCONTROL, 0x80000001);
  MCFWriteReg32(&st, DMCONTROL, 0x80000001);
  MCFWriteReg32(&st, DMCONTROL, 0x80000003);
  MCFWriteReg32(&st, DMCONTROL, 0x40000001);
  DELAY_US(10000);
  float_pins();
}

void fp_detach(void) {
  float_pins();
}
