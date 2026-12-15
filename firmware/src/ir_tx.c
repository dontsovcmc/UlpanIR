#include "ir_tx.h"
#include "board.h"
#include "config.h"
#include "ir_timing.h"

static uint32_t seg_ticks[IR_FRAME_MAX];
static uint32_t carrier_hz;
static volatile uint8_t seg_count, seg_idx, frames_left;
static uint32_t gap_ticks; /* end of a frame to the start of the next one */
static volatile bool in_gap;
static volatile bool busy, emit_ir;

static void set_carrier(uint32_t hz) { /* the carrier runs continuously; only its output is gated */
    if (hz == carrier_hz) return;
    ir_carrier_t c = ir_carrier_ticks(FREQ_SYS, hz);
    TMR1_PWMCycleCfg(c.period);
    TMR1_PWMActDataWidth(c.active);
    carrier_hz = hz;
}

static inline void carrier(bool on) {
    if (on && emit_ir) TMR1_PWMEnable(); else TMR1_PWMDisable(); /* disabled: pin falls back to GPIO low */
}

void ir_tx_init(void) {
    if (IR_PIN_REMAP) GPIOPinRemap(ENABLE, RB_PIN_TMR1);
    PIN_CLR(IR_PORT_B, IR_PIN);
    PIN_OUT_PP(IR_PORT_B, IR_PIN);

    TMR1_PWMInit(High_Level, PWM_Times_1);
    set_carrier(IR_CARRIER_HZ);
    carrier(false);
    TMR1_Enable(); /* carrier runs continuously, output is gated */

    TMR0_ITCfg(ENABLE, TMR0_3_IT_CYC_END);
    PFIC_EnableIRQ(TMR0_IRQn);
}

bool ir_tx_busy(void) { return busy; }

void ir_tx_stop(void) {
    PFIC_DisableIRQ(TMR0_IRQn);
    TMR0_Disable();
    TMR0_ClearITFlag(TMR0_3_IT_CYC_END);
    carrier(false);
    led_set(0);
    frames_left = 0;
    in_gap = false;
    busy = false;
    PFIC_EnableIRQ(TMR0_IRQn);
}

bool ir_tx_start(const ir_frame_t *f, bool emit) { return ir_tx_start_repeated(f, emit, 1, 0); }

bool ir_tx_start_repeated(const ir_frame_t *f, bool emit, uint8_t count, uint16_t period_ms) {
    if (busy || f == 0 || f->count == 0 || f->overflow || count == 0) return false;
    if (f->carrier_hz) set_carrier(f->carrier_hz);
    uint32_t frame_half_us = 0;
    for (uint8_t i = 0; i < f->count; i++) frame_half_us += f->half_us[i];
    uint32_t period_half_us = (uint32_t)period_ms * 2000u;
    uint32_t gap = period_half_us > frame_half_us ? period_half_us - frame_half_us : 2000u; /* at least 1 ms */
    gap_ticks = (uint32_t)((uint64_t)FREQ_SYS * gap / 2000000u);
    frames_left = count - 1;
    in_gap = false;
    emit_ir = emit;
    for (uint8_t i = 0; i < f->count; i++) seg_ticks[i] = ir_half_us_to_ticks(FREQ_SYS, f->half_us[i]);
    seg_count = f->count;
    seg_idx = 0;
    busy = true;
    led_set(1);
    carrier(true); /* segment 0 is a mark */
    TMR0_ClearITFlag(TMR0_3_IT_CYC_END);
    TMR0_TimerInit(seg_ticks[0]);
    return true;
}

__INTERRUPT __HIGH_CODE void TMR0_IRQHandler(void) {
    TMR0_ClearITFlag(TMR0_3_IT_CYC_END);
    if (in_gap) { /* gap over: the next copy of the frame */
        in_gap = false;
        seg_idx = 0;
        R32_TMR0_CNT_END = seg_ticks[0];
        led_set(1);
        carrier(true);
        return;
    }
    uint8_t i = seg_idx + 1;
    if (i < seg_count) {
        R32_TMR0_CNT_END = seg_ticks[i];
        carrier((i & 1) == 0); /* even segments are marks */
        seg_idx = i;
    } else if (frames_left) {
        frames_left--;
        carrier(false);
        led_set(0);
        in_gap = true;
        R32_TMR0_CNT_END = gap_ticks;
    } else {
        carrier(false);
        TMR0_Disable();
        led_set(0);
        busy = false;
    }
}
