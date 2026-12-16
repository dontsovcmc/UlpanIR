// Несущая ИК на площадке IRK пульта (сток ключа Q4, катоды LED1/LED2), без осциллографа: длительности уровней
// с шагом 1/80 мкс (RMT), разбор — частота, разброс, доля периода с открытым ключом.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace core {

constexpr uint32_t CARRIER_TICK_HZ = 80000000;  // 12,5 нс
constexpr uint32_t CARRIER_DEFAULT_MS = 5000;
constexpr uint32_t CARRIER_MAX_MS = 30000;
constexpr size_t CARRIER_MAX_DUR = 4096;  // длительностей за один замер

// Захват: длительности уровней пачек несущей, подряд. level[i] = 0 — ключ открыт (светодиоды горят).
// Длительность 0 — конец пачки (дальше тишина). Возвращает число длительностей; 0 — сигнала не было.
class CarrierProbe {
 public:
  virtual bool available() = 0;  // есть ли вывод под замер (на S3 — нет)
  virtual size_t capture(uint8_t *level, uint32_t *ticks, size_t cap, uint32_t timeout_ms) = 0;

 protected:
  ~CarrierProbe() = default;
};

struct CarrierStats {
  uint32_t periods = 0;    // периодов в расчёте
  uint32_t bursts = 0;     // пачек
  uint32_t hz = 0;         // по медиане периода
  uint32_t period_ns = 0;
  uint32_t min_hz = 0, max_hz = 0;  // 5-й и 95-й процентиль
  uint32_t low_permille = 0;        // доля периода с открытым ключом, ‰ (по медианам)
};

// Период — «открыт» + следующее «закрыт» внутри одной пачки; последнее «закрыт» пачки (тишина) не берётся.
// Периоды вне 10–50 мкс (20–100 кГц) — помехи, отбрасываются.
CarrierStats carrier_stats(const uint8_t *level, const uint32_t *ticks, size_t n, uint32_t tick_hz);

// Строка без `# `: `carrier: 38.00 кГц, период 26.32 мкс (37.9–38.1 кГц), ключ открыт 33 % периода, …`.
void carrier_format(const CarrierStats &s, char *out, size_t cap);

}  // namespace core
