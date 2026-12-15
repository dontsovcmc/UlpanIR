/* UlpanIR: button A/B -> NEC frame with repeats while held; codes from DataFlash settings;
 * both buttons 4 s -> BLE configuration mode. Button released and frame done -> power latch released
 * (low battery: the indicator fades out first). */
#include "battery.h"
#include "ble_config.h"
#include "board.h"
#include "config.h"
#include "dispatch.h"
#include "ir_tx.h"
#include "log.h"
#include "nec.h"
#include "panasonic.h"
#include "power.h"
#include "remote.h"
#include "settings_store.h"

static nec_frame_t frame;

static void send(const out_t *o) {
    if (o->kind == OUT_REPEAT) {
        nec_encode_repeat(&frame);
    } else if (o->kind == OUT_UNASSIGNED) {
        nec_encode(0, 0, false, &frame); /* only the duration of a full frame is used */
    } else if (o->code.panasonic) {
        panasonic_encode(o->code.address, o->code.command, &frame);
    } else {
        nec_encode(o->code.address, o->code.command, o->code.extended, &frame);
    }
    ir_tx_start(&frame, o->kind != OUT_UNASSIGNED); /* no code: indicator flash, no IR */
}

/* Low battery after release: the indicator fades out over total_ms (software PWM, 2 ms period).
 * Returns false if a button is pressed meanwhile; *spent_ms gets the time taken. */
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

int main(void) {
    SetSysClock(CLK_SOURCE_PLL_60MHz);
    board_init();
    log_init();
    ir_tx_init();

    settings_t settings;
    bool stored = settings_load(&settings);
    LOG("boot: UlpanIR fw %d.%d.%d", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH);
#if defined(TEST_CODES) && TEST_CODES
    if (!settings.a.assigned && !settings.b.assigned) {
        settings.a = (button_code_t){true, false, TEST_CODE_A_ADDRESS, TEST_CODE_A_COMMAND, false};
        settings.b = (button_code_t){true, false, TEST_CODE_B_ADDRESS, TEST_CODE_B_COMMAND, false};
    }
#endif
    log_settings(stored ? "settings" : "settings (flash empty or damaged)", &settings);

    const remote_cfg_t cfg = {dispatch_period_ms(settings.repeat_hz), settings.repeat_mode == REPEAT_NEC_CODE,
                              DEBOUNCE_MS, CONFIG_HOLD_MS};
    remote_t remote;
    remote_init(&remote, &cfg);
    uint16_t vbat = battery_measure_mv(); /* before the first frame: no IR load on the battery */
    power_t pwr;
    power_init(&pwr, DEBOUNCE_MS, vbat < LOW_BATT_MV);
    LOG("battery %u mV%s", vbat, vbat < LOW_BATT_MV ? " (low: fade-out after release)" : "");

    uint32_t now = 0;
    for (;;) {
        mDelaymS(1);
        now++;
        action_t a = remote_tick(&remote, now, btn_a_down(), btn_b_down());
        if (a.kind == ACT_STOP) {
            LOG("%lu ms: both buttons, IR stopped", now);
            ir_tx_stop(); /* both buttons: no IR at all */
        }
        if (a.kind == ACT_CONFIG) {
            LOG("%lu ms: both buttons %u ms -> config mode", now, CONFIG_HOLD_MS);
            ble_config_run(&settings); /* does not return */
        }
        out_t o = dispatch_action(&settings, a);
        if (o.kind != OUT_NONE && !ir_tx_busy()) {
            /* a frame lasts <= 89 ms (Panasonic), below the shortest 100 ms period: busy here means a missed tick */
            if (o.kind == OUT_UNASSIGNED)
                LOG("%lu ms: %c has no code: flash, no IR", now, a.button == BTN_A ? 'A' : 'B');
            else if (o.kind == OUT_REPEAT)
                LOG("%lu ms: %c NEC repeat", now, a.button == BTN_A ? 'A' : 'B');
            else
                LOG("%lu ms: %c %s frame 0x%X/0x%02X", now, a.button == BTN_A ? 'A' : 'B', o.code.panasonic ? "Panasonic" : "NEC",
                    o.code.address, o.code.command);
            send(&o);
        } else if (o.kind != OUT_NONE) {
            LOG("%lu ms: frame skipped, previous one still sending", now);
        }

        power_event_t pe = power_tick(&pwr, now, btn_a_down() || btn_b_down(), ir_tx_busy());
        if (pe == PWR_EV_FADE) {
            uint32_t spent = 0;
            bool done = fade_out(FADE_MS, &spent);
            now += spent;
            LOG("%lu ms: low battery fade-out %s", now, done ? "done" : "cut short by a press");
            pe = power_fade_done(&pwr, done);
        }
        if (pe == PWR_EV_OFF) {
            LOG("%lu ms: released, power off", now);
            power_hold(0); /* the board goes dark here; still powered only while a button is down again */
        } else if (pe == PWR_EV_ON) {
            LOG("%lu ms: pressed again, power held", now);
            power_hold(1);
        }
    }
}
