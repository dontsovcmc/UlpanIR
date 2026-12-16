#include "core/carrier.h"

#include <stdio.h>
#include <stdlib.h>

namespace core {

namespace {

int cmp_u32(const void *a, const void *b) {
  uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
  return x < y ? -1 : x > y;
}

uint32_t pct(uint32_t *v, size_t n, size_t p) { return v[(n - 1) * p / 100]; }

uint32_t periods[CARRIER_MAX_DUR / 2];
uint32_t lows[CARRIER_MAX_DUR / 2];

}  // namespace

CarrierStats carrier_stats(const uint8_t *level, const uint32_t *ticks, size_t n, uint32_t tick_hz) {
  CarrierStats s;
  const uint32_t lo = tick_hz / 100000, hi = tick_hz / 20000;  // 10 и 50 мкс в тиках
  size_t np = 0;
  bool in_burst = false;
  for (size_t i = 0; i < n; i++) {
    if (ticks[i] == 0) {
      in_burst = false;
      continue;
    }
    if (!in_burst) {
      in_burst = true;
      s.bursts++;
    }
    // «открыт» (0), за ним «закрыт» (1), и после «закрыт» пачка ещё идёт — иначе это тишина
    if (level[i] != 0 || i + 2 >= n || level[i + 1] != 1 || ticks[i + 1] == 0 || ticks[i + 2] == 0) continue;
    uint32_t p = ticks[i] + ticks[i + 1];
    if (p < lo || p > hi || np >= sizeof periods / sizeof periods[0]) continue;
    periods[np] = p;
    lows[np] = ticks[i];
    np++;
  }
  s.periods = (uint32_t)np;
  if (!np) return s;
  qsort(periods, np, sizeof periods[0], cmp_u32);
  qsort(lows, np, sizeof lows[0], cmp_u32);
  uint32_t med = pct(periods, np, 50);
  s.period_ns = (uint32_t)((uint64_t)med * 1000000000u / tick_hz);
  s.hz = (uint32_t)(((uint64_t)tick_hz + med / 2) / med);
  s.min_hz = (uint32_t)(tick_hz / pct(periods, np, 95));
  s.max_hz = (uint32_t)(tick_hz / pct(periods, np, 5));
  s.low_permille = (uint32_t)((uint64_t)pct(lows, np, 50) * 1000 / med);
  return s;
}

void carrier_format(const CarrierStats &s, char *out, size_t cap) {
  if (!s.periods) {
    snprintf(out, cap, "carrier: несущей нет (пачек %lu)", (unsigned long)s.bursts);
    return;
  }
  snprintf(out, cap,
           "carrier: %lu.%02lu кГц, период %lu.%02lu мкс (%lu.%01lu–%lu.%01lu кГц), ключ открыт %lu %% периода, "
           "периодов %lu, пачек %lu",
           (unsigned long)(s.hz / 1000), (unsigned long)(s.hz % 1000 / 10), (unsigned long)(s.period_ns / 1000),
           (unsigned long)(s.period_ns % 1000 / 10), (unsigned long)(s.min_hz / 1000),
           (unsigned long)(s.min_hz % 1000 / 100), (unsigned long)(s.max_hz / 1000),
           (unsigned long)(s.max_hz % 1000 / 100), (unsigned long)((s.low_permille + 5) / 10),
           (unsigned long)s.periods, (unsigned long)s.bursts);
}

}  // namespace core
