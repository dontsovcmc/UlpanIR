// `#carrier`: несущая на площадке IRK пульта — RMT RX 80 МГц на PIN_IRK со встроенной подтяжкой к 3V3.
// На время замера приёмник ИК отдаёт память RMT (IrRmt::pause/resume).
#pragma once
#include "core/carrier.h"
#include "port/ir_rmt.h"

class CarrierRmt : public core::CarrierProbe {
 public:
  explicit CarrierRmt(IrRmt &ir) : ir_(ir) {}
  bool available() override;
  size_t capture(uint8_t *level, uint32_t *ticks, size_t cap, uint32_t timeout_ms) override;

 private:
  IrRmt &ir_;
};
