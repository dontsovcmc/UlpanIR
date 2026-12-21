/* UlpanIR pocket firmware (docs/superpowers/specs/2026-12-20-pocket-firmware-design.md): built-in codes (pocket.h,
 * make arguments), no Bluetooth, no config mode. Button A/B -> IR frame as in main.c; released -> power latch released.
 * A button held POCKET_STUCK_MS or both buttons -> IR stopped, latch released, chip asleep: a pressed button keeps the
 * board powered, so the chip sleeps and looks at the buttons every POCKET_POLL_MS; both up -> software reset, and the
 * fresh start releases the latch as after any press (or sends the code if a button is pressed again by then). */
#include "battery.h"
#include "board.h"
#include "config.h"
#include "dispatch.h"
#include "ir_out.h"
#include "ir_tx.h"
#include "log.h"
#include "pocket.h"
#include "power.h"
#include "remote.h"
#include "slot_store.h"

/* Low battery after release: the indicator fades out over total_ms (as main.c). */
static bool fade_out(uint32_t total_ms, uint32_t *spent_ms) {
    uint32_t t = 0;
    for (; t < total_ms; t += 2) {
        if (btn_a_down() || btn_b_down()) {
            led_set(0);
            *spent_ms = t;
            return false;
        }
        uint32_t on_us = (uint32_t)power_fade_level(t, total_ms) * 2; /* level 0..1000 of 2000 us */
        if (on_us) {
            led_set(1);
            mDelayuS(on_us);
        }
        led_set(0);
        if (on_us < 2000) mDelayuS(2000 - on_us);
    }
    *spent_ms = t;
    return true;
}

/* Sleep: how often the buttons are looked at. A press within this time after the release is not seen (the chip
 * still sleeps, the button counts as held); 200 ms is shorter than a teacher takes the remote out and presses. */
#define POCKET_POLL_MS 200

/* The RTC trigger only wakes the chip from sleep. */
__INTERRUPT __HIGH_CODE void RTC_IRQHandler(void) { R8_RTC_FLAG_CTRL = (RB_RTC_TMR_CLR | RB_RTC_TRIG_CLR); }

static void buttons_mode(GPIOModeTypeDef m) {
    if (BTN_A_PORT_B) GPIOB_ModeCfg(BTN_A_PIN, m); else GPIOA_ModeCfg(BTN_A_PIN, m);
    if (BTN_B_PORT_B) GPIOB_ModeCfg(BTN_B_PIN, m); else GPIOA_ModeCfg(BTN_B_PIN, m);
}

/* Buttons are read with the pull-ups on for a moment only: the button nodes are already high through R1/D3 when
 * released, and the MCU side of D1/D2 charges in microseconds. */
static bool both_up(void) {
    buttons_mode(GPIO_ModeIN_PU);
    DelayUs(20);
    return !btn_a_down() && !btn_b_down();
}

/* Does not return. Why not Shutdown without wake-up (the first version): after both buttons are released the rail
 * (C4 22 uF) is drained only by the sleeping chip, ~1 uA, for tens of seconds; a press in that time brings the power
 * back without a reset and the remote looks dead (review 20.12.2026). Waking up from Shutdown is a reset that would
 * send a frame again while the button is still held. So: sleep with RAM kept, RTC wake-up every POCKET_POLL_MS. */
static void pocket_sleep(void) {
    ir_tx_stop();
    PFIC_DisableIRQ(TMR0_IRQn);
    led_set(0);
    power_hold(0);
    R16_PA_INT_EN = 0;
    R16_PB_INT_EN = 0;
    LClk32K_Cfg(Clk32K_LSI, ENABLE);
    LClk32K_Select(Clk32K_LSI); /* no 32 kHz crystal on the board */
    sys_safe_access_enable();
    R8_SLP_WAKE_CTRL = (R8_SLP_WAKE_CTRL & ~(RB_SLP_USB_WAKE | RB_SLP_GPIO_WAKE | RB_SLP_BAT_WAKE)) | RB_SLP_RTC_WAKE;
    sys_safe_access_disable();
    R8_RTC_FLAG_CTRL = (RB_RTC_TMR_CLR | RB_RTC_TRIG_CLR);
    PFIC_EnableIRQ(RTC_IRQn);
    for (;;) {
        if (both_up()) {
            mDelaymS(DEBOUNCE_MS); /* a bounce of a still pressed button is not a release */
            if (both_up()) {
                LOG("released after sleep -> restart");
#ifdef DEBUG
                while (!(R8_UART1_LSR & RB_LSR_TX_ALL_EMP)) {
                }
#endif
                SYS_ResetExecute();
            }
        }
        /* Pull-down while asleep: no current through a pressed button (25-90 uA each), no floating input. */
        buttons_mode(GPIO_ModeIN_PD);
#ifdef DEBUG
        while (!(R8_UART1_LSR & RB_LSR_TX_ALL_EMP)) {
        } /* the log line out before the clock stops */
#endif
        RTC_TRIGFunCfg((uint32_t)POCKET_POLL_MS * 32768 / 1000);
        LowPower_Sleep(RB_PWR_RAM2K | RB_PWR_RAM24K | RB_XT_PRE_EN); /* as src/hal_sleep.c, without the radio */
        HSECFG_Current(HSE_RCur_100); /* back to rated current (lowered for sleep) */
    }
}

int main(void) {
    SetSysClock(CLK_SOURCE_PLL_60MHz);
    board_init();
    log_init();
    ir_tx_init();

    settings_t settings;
    const char *bad = pocket_settings(&settings);
    LOG("boot: UlpanIR pocket fw %d.%d.%d, sleep after %u ms held", FW_VERSION_MAJOR, FW_VERSION_MINOR,
        FW_VERSION_PATCH, POCKET_STUCK_MS);
    slot_confirm_running(); /* as main.c: after flashing by cable the bootloader keeps starting slot A */
    if (bad) LOG("built-in codes rejected: %s -> buttons without a code", bad);
    log_settings("codes", &settings);

    remote_cfg_t cfg = {.debounce_ms = DEBOUNCE_MS, .config_hold_ms = 0}; /* no config mode */
    dispatch_remote_cfg(&settings, &cfg);
    remote_t remote;
    remote_init(&remote, &cfg);
    pocket_t pocket;
    pocket_init(&pocket, DEBOUNCE_MS, POCKET_STUCK_MS);
    uint16_t vbat = battery_measure_mv(); /* before the first frame: no IR load on the battery */
    power_t pwr;
    power_init(&pwr, DEBOUNCE_MS, vbat < LOW_BATT_MV);
    LOG("battery %u mV%s", vbat, vbat < LOW_BATT_MV ? " (low: fade-out after release)" : "");

    uint32_t now = 0;
    for (;;) {
        mDelaymS(1);
        now++;
        bool a_down = btn_a_down(), b_down = btn_b_down();
        if (pocket_tick(&pocket, now, a_down, b_down)) {
            LOG("%lu ms: %s -> sleep until released", now, a_down && b_down ? "both buttons" : "button held");
            pocket_sleep();
        }
        action_t a = remote_tick(&remote, now, a_down, b_down);
        if (a.kind == ACT_STOP) {
            LOG("%lu ms: both buttons, IR stopped", now);
            ir_tx_stop();
        }
        out_t o = dispatch_action(&settings, a);
        if (o.kind != OUT_NONE && !ir_tx_busy()) {
            if (o.kind == OUT_UNASSIGNED)
                LOG("%lu ms: %c has no code: double flash, no IR", now, a.button == BTN_A ? 'A' : 'B');
            else if (o.kind == OUT_REPEAT)
                LOG("%lu ms: %c %s repeat code", now, a.button == BTN_A ? 'A' : 'B', ir_protocol(o.code.protocol)->name);
            else
                LOG("%lu ms: %c %s frame 0x%lX/0x%X", now, a.button == BTN_A ? 'A' : 'B', ir_protocol(o.code.protocol)->name,
                    (unsigned long)o.code.address, o.code.command);
            ir_out_send(&o);
        } else if (o.kind != OUT_NONE) {
            LOG("%lu ms: frame skipped, previous one still sending", now);
        }

        power_event_t pe = power_tick(&pwr, now, a_down || b_down, ir_tx_busy());
        if (pe == PWR_EV_FADE) {
            uint32_t spent = 0;
            bool done = fade_out(FADE_MS, &spent);
            now += spent;
            LOG("%lu ms: low battery fade-out %s", now, done ? "done" : "cut short by a press");
            pe = power_fade_done(&pwr, done);
            /* the fade means a release; pocket_tick did not run meanwhile: a new press counts the 3 s anew */
            pocket_init(&pocket, DEBOUNCE_MS, POCKET_STUCK_MS);
        }
        if (pe == PWR_EV_OFF) {
            LOG("%lu ms: released, power off", now);
            power_hold(0);
        } else if (pe == PWR_EV_ON) {
            LOG("%lu ms: pressed again, power held", now);
            power_hold(1);
        }
    }
}
