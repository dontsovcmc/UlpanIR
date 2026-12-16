/* UlpanIR. Mode "IR remote": button A/B -> IR frame of the button's protocol, repeated while held as the protocol does;
 * codes from DataFlash settings; button released and frame done -> power latch released (low battery: the indicator
 * fades out first). Mode "Bluetooth": keys to a laptop or phone (ble_hid.c). Both buttons 4 s -> BLE configuration
 * mode, in both modes. */
#include "battery.h"
#include "ble_config.h"
#include "ble_hid.h"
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

static void send(const out_t *o) {
    int err;
    if (o->kind == OUT_UNASSIGNED) {
        button_code_t none = {true, IRP_NEC, 0, 0};
        err = ir_encode(&none, false, &frame); /* only the duration of a full frame is used */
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
    bool sw_reset = SYS_GetLastResetSta() == RST_STATUS_SW;
    board_init();
    log_init();
    ir_tx_init();

    settings_t settings;
    bool stored = settings_load(&settings);
    LOG("boot: UlpanIR fw %d.%d.%d", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH);
    /* Started: confirm this slot as the active one, before IR and radio (add-web-fw-update, design.md
     * decision 3). Writes DataFlash only on the first start after an update or after flashing by cable. */
    slot_confirm_running();
#if defined(TEST_CODES) && TEST_CODES
    if (!settings.a.assigned && !settings.b.assigned) {
        settings.a = (button_code_t){true, IRP_NEC, TEST_CODE_A_ADDRESS, TEST_CODE_A_COMMAND};
        settings.b = (button_code_t){true, IRP_NEC, TEST_CODE_B_ADDRESS, TEST_CODE_B_COMMAND};
    }
#endif
    log_settings(stored ? "settings" : "settings (flash empty or damaged)", &settings);

    /* The Bluetooth session restarts the chip to enter the config mode (design.md decision 9): software reset with
     * both buttons still down -> config mode at once. Other software resets come with the buttons released. */
    if (sw_reset && btn_a_down() && btn_b_down()) {
        LOG("restart with both buttons down -> config mode");
        ble_config_run(&settings); /* does not return */
    }
    if (settings.mode == MODE_BLE) {
#if !HAS_HOLD
        while (!btn_a_down() && !btn_b_down()) mDelaymS(1); /* dev board: powered without a press, wait for one */
#endif
        ble_hid_run(&settings); /* does not return */
    }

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
                LOG("%lu ms: %c has no code: flash, no IR", now, a.button == BTN_A ? 'A' : 'B');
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
