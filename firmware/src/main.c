/* UlpanIR: button A/B -> IR frame of the button's protocol, repeated while held as the protocol does; codes from DataFlash settings;
 * both buttons 4 s -> BLE configuration mode. Button released and frame done -> power latch released
 * (low battery: the indicator fades out first). */
#include "battery.h"
#include "ble_config.h"
#include "board.h"
#include "config.h"
#include "dispatch.h"
#include "ir_tx.h"
#include "log.h"
#include "ir_encode.h"
#include "power.h"
#include "remote.h"
#include "settings_store.h"
#include "toggle_store.h"
#include "slot_store.h"

static ir_frame_t frame;
static bool toggle; /* RC5/RC6 toggle bit of the current press */

/* Button without a code: the indicator goes «blink-blink» — 80 ms on, 120 ms off, 80 ms on — and no IR.
 * Built as an LED-only frame of 25 + 30 + 25 ms (a duration must fit 16 bits of half-microseconds), sent twice
 * with a 200 ms period; the LED stays on for the whole frame. */
#define NOCODE_FLASH_HALF_US 50000u /* 25 ms */
#define NOCODE_PERIOD_MS     200
static void flash_no_code(void) {
    ir_frame_begin(&frame, IR_CARRIER_HZ);
    ir_frame_add(&frame, true, NOCODE_FLASH_HALF_US);
    ir_frame_add(&frame, false, 60000u); /* 30 ms, still lit: the LED follows the frame, not its marks */
    ir_frame_add(&frame, true, NOCODE_FLASH_HALF_US);
    ir_frame_end(&frame);
    ir_tx_start_repeated(&frame, false, 2, NOCODE_PERIOD_MS);
}

static void send(const out_t *o) {
    int err;
    if (o->kind == OUT_UNASSIGNED) {
        flash_no_code();
        return;
    } else if (o->kind == OUT_REPEAT) {
        err = ir_encode_repeat(&o->code, &frame);
    } else {
        if (o->new_press && ir_protocol(o->code.protocol)->hold == HOLD_TOGGLE) toggle = toggle_next();
        err = ir_encode(&o->code, toggle, &frame);
    }
    if (err) {
        LOG("frame not built: %s 0x%lX/0x%X", ir_protocol(o->code.protocol)->name, (unsigned long)o->code.address,
            o->code.command);
        return;
    }
    ir_tx_start(&frame, true);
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
    /* Started: confirm this slot as the active one, before IR and radio (add-web-fw-update, design.md
     * decision 3). Writes DataFlash only on the first start after an update or after flashing by cable. */
    slot_confirm_running();
    log_settings(stored ? "settings" : "settings (flash empty or damaged)", &settings);

    remote_cfg_t cfg = {.debounce_ms = DEBOUNCE_MS, .config_hold_ms = CONFIG_HOLD_MS};
    dispatch_remote_cfg(&settings, &cfg);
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
            /* every protocol's frame is shorter than its period (docs/ir_protocols.md): busy here means a missed tick */
            if (o.kind == OUT_UNASSIGNED)
                LOG("%lu ms: %c has no code: double flash, no IR", now, a.button == BTN_A ? 'A' : 'B');
            else if (o.kind == OUT_REPEAT)
                LOG("%lu ms: %c %s repeat code", now, a.button == BTN_A ? 'A' : 'B', ir_protocol(o.code.protocol)->name);
            else
                LOG("%lu ms: %c %s frame 0x%lX/0x%X", now, a.button == BTN_A ? 'A' : 'B', ir_protocol(o.code.protocol)->name,
                    (unsigned long)o.code.address, o.code.command);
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
