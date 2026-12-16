/* Glue between the pure logic (hid_buttons.c, hid_session.c, hid_keys.c) and the WCH stack with the HID profile of
 * the SDK examples (vendor/ch592/BLE/Profile/hiddev.c, our hid_service.c). design.md decisions 2-7, 9. */
#include "ble_hid.h"
#include "HAL.h"
#include "battery.h"
#include "battservice.h"
#include "board.h"
#include "bond_store.h"
#include "config.h"
#include "hal_sleep.h"
#include "hid_buttons.h"
#include "hid_keys.h"
#include "hid_service.h"
#include "hid_session.h"
#include "hiddev.h"
#include "hidkbd.h"
#include "log.h"
#include "proto.h"

#define EVT_BUTTONS 0x0001
#define EVT_SESSION 0x0002
#define EVT_LINK    0x0004
#define EVT_END     0x0008
#define EVT_RELEASE 0x0010

#define POLL_MS         10  /* buttons while one is down or bouncing */
#define SEARCH_TICK_MS  50  /* indicator blink while searching */
#define LINKED_TICK_MS  1000
#define LINK_POLL_MS    50  /* connected, waiting for encryption and notifications */
#define END_MS          200 /* link closed: let the host see it before the power goes */
#define RELEASE_RETRY_MS 10 /* "all keys released" did not fit in the radio queue: again until it goes */
#define ADV_INT_MIN     48  /* 30-50 ms in 0.625 ms units, as the SDK's initial HID advertising */
#define ADV_INT_MAX     80

static tmosTaskID task_id = INVALID_TASK_ID;
static settings_t *work;
static hid_buttons_t buttons;
static hid_session_t session;
static uint16_t conn_handle = GAP_CONNHANDLE_INIT;
static bool connected;
static bool to_config; /* ending into the config mode, not off */
static bool ending;
static uint8_t batt_percent;
static volatile bool button_irq;
static uint8_t release_id, release_len; /* a release report still to send, release_len = 0: none */
static uint8_t release_report[HID_KEYBOARD_LEN];
static uint8_t held_id, held_len; /* a "hold" key (video) down on the host until its button is released; 0: none */
static hb_event_t held_button;

static uint32_t now_ms(void) { return TMOS_GetSystemClock() * 5 / 8; } /* 625 us ticks */

/* ---- buttons: falling edge wakes the chip; then polled while a button is down ---- */
__INTERRUPT __HIGH_CODE void GPIOA_IRQHandler(void) {
    GPIOA_ClearITFlagBit(0xFFFF);
    button_irq = true;
}
__INTERRUPT __HIGH_CODE void GPIOB_IRQHandler(void) {
    GPIOB_ClearITFlagBit(0xFFFF);
    button_irq = true;
}

static void buttons_irq_init(void) {
    if (BTN_A_PORT_B) GPIOB_ITModeCfg(BTN_A_PIN, GPIO_ITMode_FallEdge); else GPIOA_ITModeCfg(BTN_A_PIN, GPIO_ITMode_FallEdge);
    if (BTN_B_PORT_B) GPIOB_ITModeCfg(BTN_B_PIN, GPIO_ITMode_FallEdge); else GPIOA_ITModeCfg(BTN_B_PIN, GPIO_ITMode_FallEdge);
    PFIC_EnableIRQ(GPIO_A_IRQn);
    PFIC_EnableIRQ(GPIO_B_IRQn);
    PWR_PeriphWakeUpCfg(ENABLE, RB_SLP_GPIO_WAKE, Long_Delay);
}

/* ---- keys: pressed, then all released, so the host has no auto-repeat ---- */
/* The release goes out or is retried every RELEASE_RETRY_MS while the link lasts: a "pressed" without a "released"
 * would make the host repeat the arrow. Returns true when nothing is left to send. */
static bool flush_release(void) {
    if (!release_len) return true;
    if (!connected) { /* the host releases all keys of a device that disconnected */
        release_len = 0;
        return true;
    }
    if (HidDev_Report(release_id, HID_REPORT_TYPE_INPUT, release_len, release_report) == SUCCESS) {
        release_len = 0;
        return true;
    }
    tmos_start_task(task_id, EVT_RELEASE, MS1_TO_SYSTEM_TIME(RELEASE_RETRY_MS));
    return false;
}

/* tap: press and release at once even for a "hold" key — the press that woke the remote is sent when the link
 * comes, its button is long released by then. */
static void send_key(hb_event_t button, bool tap) {
    if (button != HB_A && button != HB_B) return;
    uint8_t key = button == HB_A ? work->key_a : work->key_b;
    const hid_key_info_t *k = hid_key(key);
    if (!k || k->report == HID_REPORT_NONE) return; /* "not used" */
    if (!flush_release()) { /* the previous key is still held on the host: this press is dropped */
        LOG("hid: %c dropped, previous release still queued", button == HB_A ? 'A' : 'B');
        return;
    }
    uint8_t press[HID_KEYBOARD_LEN] = {0};
    bool kbd = k->report == HID_REPORT_KEYBOARD;
    uint8_t id = kbd ? HID_RPT_ID_KEYBOARD : HID_RPT_ID_CONSUMER;
    uint8_t len = kbd ? HID_KEYBOARD_LEN : HID_CONSUMER_LEN;
    if (kbd) {
        press[2] = (uint8_t)k->code;
    } else {
        press[0] = LO_UINT16(k->code);
        press[1] = HI_UINT16(k->code);
    }
    if (HidDev_Report(id, HID_REPORT_TYPE_INPUT, len, press) != SUCCESS) {
        LOG("hid: %c -> key %u NOT SENT", button == HB_A ? 'A' : 'B', key);
        return;
    }
    if (k->hold && !tap) { /* released by release_key() when the button is */
        held_id = id;
        held_len = len;
        held_button = button;
        LOG("hid: %c -> key %u (usage 0x%02X), held", button == HB_A ? 'A' : 'B', key, k->code);
        return;
    }
    release_id = id;
    release_len = len;
    tmos_memset(release_report, 0, sizeof(release_report));
    if (flush_release())
        LOG("hid: %c -> key %u (usage 0x%02X)", button == HB_A ? 'A' : 'B', key, k->code);
    else
        LOG("hid: %c -> key %u (usage 0x%02X), release queued", button == HB_A ? 'A' : 'B', key, k->code);
}

/* The button of a held key was released (HB_A_UP / HB_B_UP). The release queue is empty here: send_key() presses
 * only after the previous release went out, and nothing else is pressed while a key is held. */
static void release_key(hb_event_t up) {
    hb_event_t button = up == HB_A_UP ? HB_A : up == HB_B_UP ? HB_B : HB_NONE;
    if (!held_len || button != held_button) return;
    release_id = held_id;
    release_len = held_len;
    held_len = 0;
    tmos_memset(release_report, 0, sizeof(release_report));
    if (flush_release())
        LOG("hid: %c released", button == HB_A ? 'A' : 'B');
    else
        LOG("hid: %c released, queued", button == HB_A ? 'A' : 'B');
}

/* One bonded host, the last one (design.md decision 5): a new host starts pairing -> the old bonds are erased in
 * DataFlash before the library saves the new one. Called by vendor hiddev.c (hidkbd.h). */
void hid_pair_state(uint8_t state, uint8_t status) {
    if (state == GAPBOND_PAIRING_STATE_STARTED) {
        uint8_t bonds = 0;
        GAPBondMgr_GetParameter(GAPBOND_BOND_COUNT, &bonds);
        LOG("hid: pairing started, %u old bond(s)", bonds);
        if (bonds && !bond_store_erase()) LOG("hid: old bonds NOT erased (flash)");
    } else if (state == GAPBOND_PAIRING_STATE_BOND_SAVED) {
        LOG("hid: bond saved (status 0x%02X)", status);
    } else if (status != SUCCESS) {
        LOG("hid: pairing state %u failed, status 0x%02X", state, status);
    }
}

/* ---- ending: off, or a restart into the config mode ---- */
static void end_session(bool config) {
    if (ending) return;
    ending = true;
    to_config = config;
    led_set(config); /* config: the light stays on until the restart, "keep holding" */
    hal_sleep_allow(false);
    HidDev_Close(); /* terminates the link, or stops advertising */
    tmos_start_task(task_id, EVT_END, MS1_TO_SYSTEM_TIME(END_MS));
}

static void finish(void) {
    if (to_config) { /* main sees the mark after the software reset -> config mode (decision 9) */
        LOG("hid: both buttons %u ms -> restart into the config mode", CONFIG_HOLD_MS);
        R8_GLOB_RESET_KEEP = HID_RESET_TO_CONFIG;
        SYS_ResetExecute();
    }
    LOG("hid: session over, switching off");
    power_hold(0); /* our board goes dark here, unless a button is still down */
    mDelaymS(50);
    SYS_ResetExecute(); /* still powered (dev board, button held): main waits for the next press */
}

/* ---- session ---- */
static void session_step(void) {
    if (ending) return;
    uint32_t now = now_ms();
    hs_state_t st = hid_session_tick(&session, now);
    if (st == HS_OFF) {
        end_session(false);
        return;
    }
    bool led = hid_session_led(&session, now);
    led_set(led);
    uint32_t next = st == HS_SEARCH ? SEARCH_TICK_MS : led ? HID_FLASH_MS : LINKED_TICK_MS;
    tmos_stop_task(task_id, EVT_SESSION);
    tmos_start_task(task_id, EVT_SESSION, MS1_TO_SYSTEM_TIME(next));
}

/* A button set to "not used": its press neither sends nor flashes nor wakes a pending key. */
static bool button_unused(hb_event_t e) {
    const hid_key_info_t *k = hid_key(e == HB_A ? work->key_a : e == HB_B ? work->key_b : HID_KEY_COUNT);
    return k && k->report == HID_REPORT_NONE;
}

static void buttons_step(void) {
    if (ending) return;
    uint32_t now = now_ms();
    hb_event_t e = hid_buttons_tick(&buttons, now, btn_a_down(), btn_b_down());
    if (e == HB_CONFIG) {
        end_session(true);
        return;
    }
    if (e == HB_A_UP || e == HB_B_UP)
        release_key(e);
    else if (e != HB_NONE && !button_unused(e))
        send_key(hid_session_press(&session, now, e), false);
    if (hid_buttons_busy(&buttons)) tmos_start_task(task_id, EVT_BUTTONS, MS1_TO_SYSTEM_TIME(POLL_MS));
    session_step();
}

/* Linked = encrypted (paired now or bonded before) and the host listens to the keys' report. */
static void link_step(void) {
    if (ending || !connected || session.state != HS_SEARCH) return;
    if (linkDB_State(conn_handle, LINK_ENCRYPTED) && hid_service_ready(conn_handle)) {
        LOG("hid: linked");
        send_key(hid_session_linked(&session, now_ms()), true);
        session_step();
        return;
    }
    tmos_start_task(task_id, EVT_LINK, MS1_TO_SYSTEM_TIME(LINK_POLL_MS));
}

static void advertise(bool on) {
    uint8_t v = on;
    GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(v), &v);
}

static void state_cb(gapRole_States_t state, gapRoleEvent_t *ev) {
    switch (state & GAPROLE_STATE_ADV_MASK) {
    case GAPROLE_CONNECTED:
        if (ev->gap.opcode == GAP_LINK_ESTABLISHED_EVENT) {
            conn_handle = ev->linkCmpl.connectionHandle;
            connected = true;
            LOG("hid: connected");
            link_step();
        }
        break;
    case GAPROLE_WAITING:
        if (ev->gap.opcode == GAP_LINK_TERMINATED_EVENT && connected) {
            connected = false;
            held_len = 0; /* the host releases all keys of a device that disconnected */
            LOG("hid: disconnected (reason 0x%02X)", ev->linkTerminate.reason);
            hid_session_disconnected(&session); /* linked before: off; never linked: keep searching */
            session_step();
        }
        if (!ending && session.state == HS_SEARCH) advertise(true);
        break;
    default:
        break;
    }
}

static uint8_t report_cb(uint8_t id, uint8_t type, uint16_t uuid, uint8_t oper, uint16_t *len, uint8_t *data) {
    (void)id; (void)type; (void)uuid; (void)data;
    if (oper == HID_DEV_OPER_READ) *len = 0; /* input reports are only notified */
    if (oper == HID_DEV_OPER_ENABLE) tmos_set_event(task_id, EVT_LINK);
    return SUCCESS;
}
static void evt_cb(uint8_t evt) { (void)evt; }

static hidDevCfg_t hid_cfg = {0, HID_FLAGS_REMOTE_WAKE};
static hidDevCB_t hid_cbs = {report_cb, evt_cb, NULL, state_cb};

static uint8_t batt_calc(uint16_t adc) { /* battservice.c has an ADC stub; the level is measured before the radio */
    (void)adc;
    return batt_percent;
}

/* ---- advertising: flags, appearance, HID and battery services and the name; the name also in the scan response ----
 * The name must be in the advertising packet itself: macOS lists a device by it and shows "Bluetooth Device" until it
 * connects when the name is only in the scan response (seen 16.12.2026, firmware 0.7.0). */
static uint8_t adv_data[3 + 4 + 6 + 2 + PROTO_NAME_LEN];
_Static_assert(sizeof(adv_data) <= 31, "legacy advertising data is at most 31 bytes");
static uint8_t scan_rsp[2 + PROTO_NAME_LEN];
static uint8_t device_name[GAP_DEVICE_NAME_LEN];

static void build_adv(uint16_t appearance) {
    uint8_t mac[6];
    char name[PROTO_NAME_LEN + 1];
    GetMACAddress(mac);
    proto_adv_name(mac, name);
    uint8_t a[] = {2, GAP_ADTYPE_FLAGS, GAP_ADTYPE_FLAGS_GENERAL | GAP_ADTYPE_FLAGS_BREDR_NOT_SUPPORTED,
                   3, GAP_ADTYPE_APPEARANCE, LO_UINT16(appearance), HI_UINT16(appearance),
                   5, GAP_ADTYPE_16BIT_COMPLETE, LO_UINT16(HID_SERV_UUID), HI_UINT16(HID_SERV_UUID),
                   LO_UINT16(BATT_SERV_UUID), HI_UINT16(BATT_SERV_UUID), 1 + PROTO_NAME_LEN,
                   GAP_ADTYPE_LOCAL_NAME_COMPLETE};
    tmos_memcpy(adv_data, a, sizeof(a));
    tmos_memcpy(adv_data + sizeof(a), name, PROTO_NAME_LEN);
    scan_rsp[0] = 1 + PROTO_NAME_LEN;
    scan_rsp[1] = GAP_ADTYPE_LOCAL_NAME_COMPLETE;
    tmos_memcpy(scan_rsp + 2, name, PROTO_NAME_LEN);
    tmos_memset(device_name, 0, sizeof(device_name));
    tmos_memcpy(device_name, name, PROTO_NAME_LEN);
}

static tmosEvents process_event(tmosTaskID id, tmosEvents events) {
    if (events & SYS_EVENT_MSG) {
        uint8_t *msg = tmos_msg_receive(id);
        if (msg) tmos_msg_deallocate(msg);
        return events ^ SYS_EVENT_MSG;
    }
    if (events & EVT_BUTTONS) {
        buttons_step();
        return events ^ EVT_BUTTONS;
    }
    if (events & EVT_SESSION) {
        session_step();
        return events ^ EVT_SESSION;
    }
    if (events & EVT_LINK) {
        link_step();
        return events ^ EVT_LINK;
    }
    if (events & EVT_RELEASE) {
        flush_release();
        return events ^ EVT_RELEASE;
    }
    if (events & EVT_END) {
        finish();
        return events ^ EVT_END;
    }
    return 0;
}

__HIGH_CODE __attribute__((noinline, noreturn)) static void loop(void) {
    for (;;) {
        TMOS_SystemProcess();
        if (button_irq) { /* the interrupt only flags; the event is raised here, outside the interrupt */
            button_irq = false;
            tmos_set_event(task_id, EVT_BUTTONS);
        }
    }
}

void ble_hid_run(settings_t *settings) {
    work = settings;
    hid_buttons_cfg_t bcfg = {.debounce_ms = DEBOUNCE_MS, .chord_ms = HID_CHORD_MS, .config_hold_ms = CONFIG_HOLD_MS};
    bool a = btn_a_down(), b = btn_b_down();
    uint16_t mv = battery_measure_mv(); /* before the radio starts: no RF load on the battery */
    batt_percent = proto_battery_percent(mv);
    hid_kind_t kind = hid_kind(work->key_a, work->key_b);
    LOG("hid: start, %s, battery %u mV (%u %%)", kind == HID_KIND_KEYBOARD ? "keyboard" : "remote control", mv,
        batt_percent);
    build_adv(kind == HID_KIND_KEYBOARD ? GAP_APPEARE_HID_KEYBOARD : GAP_APPEARE_GENERIC_RC);

    CH59x_BLEInit(); /* starts at the SDK default 0 dBm, as the configuration mode keeps */
    /* Bluetooth mode transmits at the chip's maximum for range (hardware/README.md, "Мощность передачи Bluetooth") */
    bStatus_t pwr = LL_SetTxPowerLevel(LL_TX_PWR_4_DBM);
    LOG("hid: tx power +4.5 dBm (LL_TX_PWR_4_DBM)%s", pwr == SUCCESS ? "" : ", refused");
    HAL_Init();
    GAPRole_PeripheralInit();
    HidDev_Init();
    task_id = TMOS_ProcessEventRegister(process_event);

    advertise(true);
    GAPRole_SetParameter(GAPROLE_ADVERT_DATA, sizeof(adv_data), adv_data);
    GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scan_rsp), scan_rsp);
    GAP_SetParamValue(TGAP_DISC_ADV_INT_MIN, ADV_INT_MIN);
    GAP_SetParamValue(TGAP_DISC_ADV_INT_MAX, ADV_INT_MAX);
    GGS_SetParameter(GGS_DEVICE_NAME_ATT, GAP_DEVICE_NAME_LEN, device_name);
    uint16_t appearance = kind == HID_KIND_KEYBOARD ? GAP_APPEARE_HID_KEYBOARD : GAP_APPEARE_GENERIC_RC;
    GGS_SetParameter(GGS_APPEARANCE_ATT, sizeof(appearance), &appearance);

    /* Just Works with bonding: the host pairs on the first connection and reconnects by itself later (decision 5) */
    uint8_t pair_mode = GAPBOND_PAIRING_MODE_WAIT_FOR_REQ, mitm = FALSE, io = GAPBOND_IO_CAP_NO_INPUT_NO_OUTPUT,
            bonding = TRUE;
    GAPBondMgr_SetParameter(GAPBOND_PERI_PAIRING_MODE, sizeof(pair_mode), &pair_mode);
    GAPBondMgr_SetParameter(GAPBOND_PERI_MITM_PROTECTION, sizeof(mitm), &mitm);
    GAPBondMgr_SetParameter(GAPBOND_PERI_IO_CAPABILITIES, sizeof(io), &io);
    GAPBondMgr_SetParameter(GAPBOND_PERI_BONDING_ENABLED, sizeof(bonding), &bonding);
    /* preferred connection: 7.5-11.25 ms, the remote may skip 20 events while idle (SDK HID example) */
    gapPeriConnectParams_t cp = {.intervalMin = 6, .intervalMax = 9, .latency = 20, .timeout = 300};
    GGS_SetParameter(GGS_PERI_CONN_PARAM_ATT, sizeof(cp), &cp);

    Batt_Setup(0, 0, 1000, NULL, NULL, batt_calc);
    Batt_MeasLevel();
    hid_service_add(kind);
    HidDev_Register(&hid_cfg, &hid_cbs);

    uint32_t t0 = now_ms();
    hid_buttons_init(&buttons, &bcfg, t0, a, b);
    hid_session_start(&session, t0);
    buttons_irq_init();
    hal_sleep_allow(true);
    tmos_set_event(task_id, EVT_BUTTONS); /* the press that woke the remote */
    loop();
}
