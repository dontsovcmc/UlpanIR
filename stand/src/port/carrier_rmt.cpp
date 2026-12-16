#include "port/carrier_rmt.h"

#include <Arduino.h>
#include <driver/gpio.h>

#include "pins.h"

#ifdef PIN_IRK

namespace {

// Пачка кончается тишиной 400 мкс (метка NEC — 560 мкс и длиннее, паузы — от 560 мкс): каждая метка — своё чтение.
// Длительность RMT — 15 бит, при 80 МГц не больше 409 мкс.
constexpr uint16_t END_TICKS = 32000;
constexpr uint8_t FILTER_TICKS = 8;  // 100 нс
// 96 символов — две половины памяти RX; заголовок NEC (9 мс, 342 периода) обрезается, коротким меткам хватает.
rmt_data_t symbols[96];

}  // namespace

bool CarrierRmt::available() { return true; }

size_t CarrierRmt::capture(uint8_t *level, uint32_t *ticks, size_t cap, uint32_t timeout_ms) {
  ir_.pause();
  size_t n = 0;
  if (rmtInit(PIN_IRK, RMT_RX_MODE, RMT_MEM_NUM_BLOCKS_2, core::CARRIER_TICK_HZ) &&
      rmtSetRxMaxThreshold(PIN_IRK, END_TICKS) && rmtSetRxMinThreshold(PIN_IRK, FILTER_TICKS)) {
    // без подтяжки закрытый ключ даёт на IRK только VBAT − ~1 В — ниже порога «1» C6
    gpio_pullup_en((gpio_num_t)PIN_IRK);
    gpio_pulldown_dis((gpio_num_t)PIN_IRK);
    uint32_t t0 = millis();
    while (millis() - t0 < timeout_ms && n + 2 * RMT_SYMBOLS_OF(symbols) + 1 < cap) {
      size_t count = RMT_SYMBOLS_OF(symbols);
      uint32_t left = timeout_ms - (millis() - t0);
      if (!rmtRead(PIN_IRK, symbols, &count, left)) break;  // тайм-аут: пачек больше нет
      for (size_t i = 0; i < count; i++) {
        const rmt_data_t &s = symbols[i];
        if (s.duration0 == 0) break;
        level[n] = s.level0;
        ticks[n++] = s.duration0;
        if (s.duration1 == 0) break;
        level[n] = s.level1;
        ticks[n++] = s.duration1;
      }
      level[n] = 1;
      ticks[n++] = 0;  // конец пачки
    }
    rmtDeinit(PIN_IRK);
  }
  pinMode(PIN_IRK, INPUT);
  ir_.resume();
  return n;
}

#else

bool CarrierRmt::available() { return false; }
size_t CarrierRmt::capture(uint8_t *, uint32_t *, size_t, uint32_t) { return 0; }

#endif
