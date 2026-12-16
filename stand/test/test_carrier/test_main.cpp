// `#carrier`: частота и доля периода с открытым ключом по длительностям уровней площадки IRK (RMT 80 МГц).
#include <unity.h>

#include <vector>

#include "../fakes/fakes.h"
#include "core/carrier.h"

static Rig *r;
void setUp() { r = new Rig; }
void tearDown() { delete r; }

// Пачки несущей: periods периодов «открыт low, закрыт high» (в тиках 80 МГц), в конце — 0 (тишина).
static void burst(std::vector<uint8_t> &l, std::vector<uint32_t> &t, int periods, uint32_t low, uint32_t high) {
  for (int i = 0; i < periods; i++) {
    l.push_back(0); t.push_back(low);
    l.push_back(1); t.push_back(high);
  }
  t.back() = 0;  // последнее «закрыт» — уже тишина: RMT отдаёт конец пачки нулём
}

// 38 кГц = 2105 тиков, 1/3 открыт = 702
void test_nec_38k_third() {
  std::vector<uint8_t> l; std::vector<uint32_t> t;
  for (int b = 0; b < 10; b++) burst(l, t, 21, 702, 1403);
  core::CarrierStats s = core::carrier_stats(l.data(), t.data(), l.size(), core::CARRIER_TICK_HZ);
  TEST_ASSERT_EQUAL_UINT32(10, s.bursts);
  TEST_ASSERT_EQUAL_UINT32(200, s.periods);  // в каждой пачке последний период без «закрыт»
  TEST_ASSERT_UINT32_WITHIN(5, 38005, s.hz);
  TEST_ASSERT_UINT32_WITHIN(3, 333, s.low_permille);
  char line[160];
  core::carrier_format(s, line, sizeof line);
  TEST_ASSERT_EQUAL_STRING(
      "carrier: 38.00 кГц, период 26.31 мкс (38.0–38.0 кГц), ключ открыт 33 % периода, периодов 200, пачек 10", line);
}

// Помехи и чужие периоды отбрасываются, медиана не уходит
void test_glitches_ignored() {
  std::vector<uint8_t> l; std::vector<uint32_t> t;
  burst(l, t, 30, 1000, 1222);  // 36 кГц, 45 %
  l.push_back(0); t.push_back(40); l.push_back(1); t.push_back(0);  // одиночная помеха 0,5 мкс
  burst(l, t, 3, 100, 100);  // 400 кГц — не несущая
  core::CarrierStats s = core::carrier_stats(l.data(), t.data(), l.size(), core::CARRIER_TICK_HZ);
  TEST_ASSERT_EQUAL_UINT32(29, s.periods);
  TEST_ASSERT_UINT32_WITHIN(5, 36004, s.hz);
  TEST_ASSERT_UINT32_WITHIN(3, 450, s.low_permille);
}

void test_command_no_signal() {
  r->io.send("#carrier 2000\n");
  r->run();
  TEST_ASSERT_EQUAL_UINT32(2000, r->carrier.asked_ms);
  TEST_ASSERT_EQUAL_STRING("# carrier: жду 2000 мс — нажмите кнопку пульта\n# carrier: несущей нет (пачек 0)\n",
                           r->out.all.c_str());
}

void test_command_bad_time_and_no_pin() {
  r->io.send("#carrier 0\n#carrier x\n");
  r->run();
  TEST_ASSERT_EQUAL_STRING("# carrier: время 1–30000 мс\n# carrier: время 1–30000 мс\n", r->out.all.c_str());
  r->out.all.clear();
  r->carrier.has_pin = false;
  r->io.send("#carrier\n");
  r->run();
  TEST_ASSERT_EQUAL_STRING("# carrier: нет вывода под площадку IRK на этой плате стенда\n", r->out.all.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_nec_38k_third);
  RUN_TEST(test_glitches_ignored);
  RUN_TEST(test_command_no_signal);
  RUN_TEST(test_command_bad_time_and_no_pin);
  return UNITY_END();
}
