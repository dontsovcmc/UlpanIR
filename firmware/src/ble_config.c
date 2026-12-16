/* BLE configuration mode (add-remote-config): GATT service of docs/ble_protocol.md on the WCH BLE stack.
 * Also the firmware update into the inactive slot (add-web-fw-update, characteristic `ota`, src/ota.h).
 * Entered from main when both buttons are held 4 s; never returns: on 60 s without commands, on both buttons held
 * 4 s again, the remote switches off (our board: power latch released) or resets (dev board: radio off).
 * Buttons work as in the normal mode meanwhile (config_buttons.h); each press is notified to the page (`button`). */
#include "ble_config.h"
#include "battery.h"
#include "HAL.h"
#include "board.h"
#include "bond_store.h"
#include "config.h"
#include "config_buttons.h"
#include "ir_out.h"
#include "ir_tx.h"
#include "log.h"
#include "ir_encode.h"
#include "ota.h"
#include "proto.h"
#include "settings_store.h"
#include "slot_store.h"

#define EVT_START   0x0001
#define EVT_BLINK   0x0002
#define EVT_TIMEOUT 0x0004
#define EVT_RESTART 0x0008
#define EVT_OFF     0x0010
#define EVT_BUTTONS 0x0020

#define TIMEOUT_MS  60000
#define ERR_REJECTED 0x80 /* the only error the page gets; the reason is in the log */
#define BLINK_ON_MS     200  /* config mode: a calm flash ... */
#define BLINK_PERIOD_MS 2000 /* ... once every 2 s (owner, 16.12.2026; was 250/250 ms) */
#define ADV_INTERVAL 160 /* 100 ms in 0.625 ms units */
#define RESTART_MS  300 /* after the accepted `end`: let the write response go out first */
#define BUTTONS_MS  2   /* button poll; repeat periods are 45 ms and longer */

__attribute__((aligned(4))) uint32_t MEM_BUF[BLE_MEMHEAP_SIZE / 4]; /* BLE stack heap, used by HAL/MCU.c */

static tmosTaskID task_id = INVALID_TASK_ID;
static settings_t *work;
static uint16_t battery_mv;
static bool led_on;
static ir_frame_t test_frame;
static cfg_buttons_t buttons;
static uint16_t conn_handle = GAP_CONNHANDLE_INIT;

/* ---- firmware update: code flash of the inactive slot through the SDK (libISP592) ---- */
static int fl_erase(uint32_t addr, uint32_t len) { return FLASH_ROM_ERASE(addr, len) != 0; }
static int fl_write(uint32_t addr, const uint32_t *buf, uint32_t len) {
    return FLASH_ROM_WRITE(addr, (void *)buf, len) != 0;
}
static void fl_read(uint32_t addr, void *buf, uint32_t len) { FLASH_ROM_READ(addr, buf, len); }
static const ota_flash_t flash_ops = {fl_erase, fl_write, fl_read};
static ota_t ota; /* static: about 400 bytes, the stack is 1 KB */

/* ---- GATT service ---- */
static uint8_t uuid_service[ATT_UUID_SIZE], uuid_config[ATT_UUID_SIZE], uuid_status[ATT_UUID_SIZE],
    uuid_ping[ATT_UUID_SIZE], uuid_test[ATT_UUID_SIZE], uuid_ota[ATT_UUID_SIZE], uuid_button[ATT_UUID_SIZE];
static gattAttrType_t service_type = {ATT_UUID_SIZE, uuid_service};

static uint8_t props_config = GATT_PROP_READ | GATT_PROP_WRITE;
static uint8_t props_status = GATT_PROP_READ;
static uint8_t props_ping = GATT_PROP_WRITE | GATT_PROP_WRITE_NO_RSP;
static uint8_t props_test = GATT_PROP_WRITE;
static uint8_t props_ota = GATT_PROP_WRITE;
static uint8_t props_button = GATT_PROP_NOTIFY;
static gattCharCfg_t button_cccd[GATT_MAX_NUM_CONN];
static uint8_t value_dummy[1]; /* values are produced in the callbacks */

static gattAttribute_t attrs[] = {
    {{ATT_BT_UUID_SIZE, primaryServiceUUID}, GATT_PERMIT_READ, 0, (uint8_t *)&service_type},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_config},
    {{ATT_UUID_SIZE, uuid_config}, GATT_PERMIT_READ | GATT_PERMIT_WRITE, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_status},
    {{ATT_UUID_SIZE, uuid_status}, GATT_PERMIT_READ, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_ping},
    {{ATT_UUID_SIZE, uuid_ping}, GATT_PERMIT_WRITE, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_test},
    {{ATT_UUID_SIZE, uuid_test}, GATT_PERMIT_WRITE, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_ota},
    {{ATT_UUID_SIZE, uuid_ota}, GATT_PERMIT_WRITE, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &props_button},
    {{ATT_UUID_SIZE, uuid_button}, 0, 0, value_dummy},
    {{ATT_BT_UUID_SIZE, clientCharCfgUUID}, GATT_PERMIT_READ | GATT_PERMIT_WRITE, 0, (uint8_t *)button_cccd},
};
#define IDX_BUTTON 12 /* value of `button` in attrs[] */

/* The saved keys changed the device kind of the Bluetooth mode: the host's bond (with the old report map) is erased,
 * the next press pairs anew (design.md decision 5). Before the write response. */
static void forget_bond(void) {
    if (bond_store_erase())
        LOG("ble: device kind changed, Bluetooth bond erased");
    else
        LOG("ble: device kind changed, but the bond erase FAILED (flash)");
}

static bool is_uuid(const gattAttribute_t *a, const uint8_t *u) {
    return a->type.len == ATT_UUID_SIZE && tmos_memcmp(a->type.uuid, u, ATT_UUID_SIZE);
}

/* Any command restarts the 60 s countdown (spec: "Тайм-аут режима настройки"). */
static void touch(void) {
    tmos_stop_task(task_id, EVT_TIMEOUT);
    tmos_start_task(task_id, EVT_TIMEOUT, MS1_TO_SYSTEM_TIME(TIMEOUT_MS));
}

static bStatus_t read_cb(uint16_t conn, gattAttribute_t *a, uint8_t *val, uint16_t *len, uint16_t offset,
                         uint16_t max_len, uint8_t method) {
    (void)conn;
    (void)method;
    touch();
    if (offset > 0) return ATT_ERR_ATTR_NOT_LONG;
    if (is_uuid(a, uuid_config) && max_len >= SETTINGS_BLOCK_LEN) {
        proto_config_read(work, val);
        *len = SETTINGS_BLOCK_LEN;
        return SUCCESS;
    }
    if (is_uuid(a, uuid_status) && max_len >= PROTO_STATUS_LEN) {
        proto_status(battery_mv, slot_running(), val);
        *len = PROTO_STATUS_LEN;
        return SUCCESS;
    }
    *len = 0;
    return ATT_ERR_ATTR_NOT_FOUND;
}

static bStatus_t write_cb(uint16_t conn, gattAttribute_t *a, uint8_t *val, uint16_t len, uint16_t offset,
                          uint8_t method) {
    (void)method;
    touch();
    if (a->type.len == ATT_BT_UUID_SIZE && BUILD_UINT16(a->type.uuid[0], a->type.uuid[1]) == GATT_CLIENT_CHAR_CFG_UUID)
        return GATTServApp_ProcessCCCWriteReq(conn, a, val, len, offset, GATT_CLIENT_CFG_NOTIFY); /* `button` on/off */
    if (offset > 0) return ATT_ERR_ATTR_NOT_LONG;
    if (is_uuid(a, uuid_ping)) {
        if (proto_ping_off(val, len)) { /* the page's "Disconnect": after the write response, like `end` */
            LOG("ble: page asked to end the config mode");
            tmos_start_task(task_id, EVT_OFF, MS1_TO_SYSTEM_TIME(RESTART_MS));
            return SUCCESS;
        }
        LOG("ble: ping");
        return SUCCESS;
    }
    if (is_uuid(a, uuid_config)) {
        const char *err = proto_config_write(val, len, work, settings_save, forget_bond);
        if (err) {
            LOG("ble: config rejected (%u bytes): %s", len, err);
            return ERR_REJECTED;
        }
        log_settings("ble: config saved", work);
        return SUCCESS;
    }
    if (is_uuid(a, uuid_test)) {
        button_code_t code;
        const char *err = proto_test_write(val, len, work, &code);
        if (err) {
            LOG("ble: test rejected (%u bytes): %s", len, err);
            return ERR_REJECTED;
        }
        if (ir_tx_busy()) { /* a test while the previous frame is still going is simply skipped */
            LOG("ble: test skipped, frame in progress");
            return SUCCESS;
        }
        LOG("ble: test %c %s frame 0x%lX/0x%X", val[0] ? 'B' : 'A', ir_protocol(code.protocol)->name, (unsigned long)code.address,
            code.command);
        if (ir_encode(&code, false, &test_frame) != 0) return ERR_REJECTED;
        const ir_protocol_info_t *p = ir_protocol(code.protocol);
        ir_tx_start_repeated(&test_frame, true, p->min_frames, p->period_ms);
        return SUCCESS;
    }
    if (is_uuid(a, uuid_ota)) {
        uint8_t rec[SLOT_RECORD_LEN];
        bool staged;
        const char *err = ota_write(&ota, val, len, rec, &staged);
        if (!err && staged) err = slot_store_write(rec);
        if (err) {
            LOG("ble: ota rejected (cmd 0x%02X, %u bytes): %s", len ? val[0] : 0, len, err);
            return ERR_REJECTED;
        }
        if (val[0] == OTA_CMD_BEGIN)
            LOG("ble: ota begin: slot %c, %lu bytes, mtu %u", ota.slot == SLOT_B ? 'B' : 'A', (unsigned long)ota.size,
                ATT_GetMTU(conn_handle));
        if (staged) {
            LOG("ble: ota image ok (SHA-256), slot %c staged for a trial start", ota.slot == SLOT_B ? 'B' : 'A');
            tmos_start_task(task_id, EVT_RESTART, MS1_TO_SYSTEM_TIME(RESTART_MS));
        }
        return SUCCESS;
    }
    return ATT_ERR_ATTR_NOT_FOUND;
}

static gattServiceCBs_t service_cbs = {read_cb, write_cb, NULL};

/* A press on the remote: tell the page which button (if it turned the notifications on). */
static void notify_press(button_t b) {
    if (conn_handle == GAP_CONNHANDLE_INIT || !(GATTServApp_ReadCharCfg(conn_handle, button_cccd) & GATT_CLIENT_CFG_NOTIFY))
        return;
    attHandleValueNoti_t noti;
    noti.pValue = GATT_bm_alloc(conn_handle, ATT_HANDLE_VALUE_NOTI, 1, NULL, 0);
    if (!noti.pValue) return;
    noti.handle = attrs[IDX_BUTTON].handle;
    noti.len = 1;
    noti.pValue[0] = b == BTN_B ? 1 : 0;
    if (GATT_Notification(conn_handle, &noti, FALSE) != SUCCESS) GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
}

/* ---- advertising ---- */
static uint8_t adv_data[3 + 2 + ATT_UUID_SIZE];
static uint8_t scan_rsp[2 + PROTO_NAME_LEN];
static uint8_t device_name[GAP_DEVICE_NAME_LEN];

static void build_adv(void) {
    uint8_t mac[6];
    char name[PROTO_NAME_LEN + 1];
    GetMACAddress(mac); /* hypothesis: least significant byte first, as BLE addresses are stored */
    proto_adv_name(mac, name);

    adv_data[0] = 2;
    adv_data[1] = GAP_ADTYPE_FLAGS;
    adv_data[2] = GAP_ADTYPE_FLAGS_GENERAL | GAP_ADTYPE_FLAGS_BREDR_NOT_SUPPORTED;
    adv_data[3] = 1 + ATT_UUID_SIZE;
    adv_data[4] = GAP_ADTYPE_128BIT_COMPLETE;
    tmos_memcpy(adv_data + 5, uuid_service, ATT_UUID_SIZE);

    scan_rsp[0] = 1 + PROTO_NAME_LEN;
    scan_rsp[1] = GAP_ADTYPE_LOCAL_NAME_COMPLETE;
    tmos_memcpy(scan_rsp + 2, name, PROTO_NAME_LEN);

    tmos_memset(device_name, 0, sizeof(device_name));
    tmos_memcpy(device_name, name, PROTO_NAME_LEN);
}

static void set_advertising(uint8_t on) { GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(on), &on); }

/* Static random address from the MAC (design.md decision 8): a laptop bonded in the Bluetooth mode knows the public
 * address and would connect to it by itself, taking the only connection from the page. Top two bits 11, one byte
 * inverted, so it differs from the public address. */
static void use_static_address(void) {
    uint8_t addr[6];
    GetMACAddress(addr);
    addr[0] ^= 0xFF;
    addr[5] |= 0xC0;
    GAP_ConfigDeviceAddr(ADDRTYPE_STATIC, addr);
}

static void state_cb(gapRole_States_t state, gapRoleEvent_t *ev) {
    uint8_t s = state & GAPROLE_STATE_ADV_MASK;
    if (s == GAPROLE_STARTED) use_static_address();
    if (s == GAPROLE_ADVERTISING) LOG("ble: advertising");
    if (s == GAPROLE_CONNECTED && ev->gap.opcode == GAP_LINK_ESTABLISHED_EVENT) {
        conn_handle = ev->linkCmpl.connectionHandle;
        LOG("ble: connected");
        /* Ask for the big MTU ourselves: a Mac left alone keeps 23, and then the page's 241-byte OTA chunk becomes a long
         * write that the remote never answers — the link drops after the 30 s ATT timeout (owner's board, 16.12.2026). */
        attExchangeMTUReq_t req = {.clientRxMTU = BLE_BUFF_MAX_LEN - 4};
        bStatus_t st = GATT_ExchangeMTU(conn_handle, &req, task_id);
        if (st != SUCCESS) LOG("ble: mtu request not sent (%d)", st);
    }
    /* after a disconnect, advertise again until the timeout switches the remote off */
    if (s == GAPROLE_WAITING) {
        LOG("ble: disconnected");
        conn_handle = GAP_CONNHANDLE_INIT;
        GATTServApp_InitCharCfg(INVALID_CONNHANDLE, button_cccd);
        set_advertising(TRUE);
    }
}

static gapRolesCBs_t role_cbs = {state_cb, NULL, NULL};
static gapBondCBs_t bond_cbs = {NULL, NULL, NULL};

/* ---- leaving the mode ---- */
/* Our board: power latch released, the remote is off until the next press (which starts the bootloader).
 * Dev board / programmer keeps power: reset -> bootloader -> normal mode, radio off. */
static void switch_off(void) {
    set_advertising(FALSE);
    led_set(0);
#if HAS_HOLD
    GPIOA_ResetBits(HOLD_PIN); /* power latch: the board loses power here */
    mDelaymS(50);
#endif
    SYS_ResetExecute(); /* still powered (dev board, programmer): restart in normal mode, radio off */
}

static tmosEvents process_event(tmosTaskID id, tmosEvents events) {
    if (events & SYS_EVENT_MSG) {
        uint8_t *msg = tmos_msg_receive(id);
        if (msg) {
            gattMsgEvent_t *g = (gattMsgEvent_t *)msg;
            if (g->hdr.event == GATT_MSG_EVENT) {
                if (g->method == ATT_MTU_UPDATED_EVENT) LOG("ble: mtu %u", g->msg.mtuEvt.MTU);
                else if (g->method == ATT_EXCHANGE_MTU_RSP) LOG("ble: mtu: the computer takes %u", g->msg.exchangeMTURsp.serverRxMTU);
                else if (g->method == ATT_ERROR_RSP) LOG("ble: mtu request refused (0x%02X)", g->msg.errorRsp.errCode);
                /* no GATT_bm_free: these carry no buffer (as in the WCH Peripheral example) */
            }
            tmos_msg_deallocate(msg);
        }
        return events ^ SYS_EVENT_MSG;
    }
    if (events & EVT_START) {
        GAPRole_PeripheralStartDevice(task_id, &bond_cbs, &role_cbs);
        return events ^ EVT_START;
    }
    if (events & EVT_BLINK) {
        led_on = !led_on;
        if (!ir_tx_busy()) led_set(led_on); /* during a test frame the LED shows the frame */
        tmos_start_task(task_id, EVT_BLINK, MS1_TO_SYSTEM_TIME(led_on ? BLINK_ON_MS : BLINK_PERIOD_MS - BLINK_ON_MS));
        return events ^ EVT_BLINK;
    }
    if (events & EVT_BUTTONS) {
        uint32_t now = TMOS_GetSystemClock() * 5 / 8; /* 0.625 ms ticks -> ms */
        cfg_event_t ev = cfg_buttons_tick(&buttons, work, now, btn_a_down(), btn_b_down());
        if (ev.off) {
            LOG("config mode: both buttons %u ms, switching off", CONFIG_HOLD_MS);
            switch_off();
        }
        if (ev.stop) ir_tx_stop(); /* both buttons: no IR at all */
        if (ev.press != BTN_NONE) {
            LOG("config mode: button %c", ev.press == BTN_A ? 'A' : 'B');
            touch(); /* the teacher is here: the 60 s countdown starts again */
            notify_press(ev.press);
        }
        if (ev.out.kind != OUT_NONE && !ir_tx_busy()) ir_out_send(&ev.out);
        tmos_start_task(task_id, EVT_BUTTONS, MS1_TO_SYSTEM_TIME(BUTTONS_MS));
        return events ^ EVT_BUTTONS;
    }
    if (events & EVT_TIMEOUT) {
        LOG("config mode: %u s without commands, switching off", TIMEOUT_MS / 1000);
        switch_off();
        return events ^ EVT_TIMEOUT;
    }
    if (events & EVT_OFF) {
        LOG("config mode: ended by the page, switching off");
        switch_off();
        return events ^ EVT_OFF;
    }
    if (events & EVT_RESTART) { /* new image staged: the next start runs it once, then it confirms itself */
        LOG("config mode: firmware updated, switching off; next start runs the new slot");
        switch_off();
        return events ^ EVT_RESTART;
    }
    return 0;
}

__HIGH_CODE __attribute__((noinline, noreturn)) static void loop(void) {
    for (;;) TMOS_SystemProcess();
}

/* Diagnostics for the developer, printed once on entering the config mode (not on every button press). */
static void log_diagnostics(void) {
#ifdef DEBUG
    uint8_t mac[6];
    GetMACAddress(mac);
    uint8_t rom_id = (uint8_t)((*(volatile uint32_t *)ROM_CFG_VERSION) & 0xFF);
    LOG("config mode: UlpanIR fw %d.%d.%d, BLE lib %s", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH,
        (const char *)VER_LIB);
    LOG("chip: R8_CHIP_ID=0x%02X, ROM_CFG_VERSION id=%u (%s: DataFlash erase only by 4 KB)", R8_CHIP_ID, rom_id,
        rom_id == DEF_CHIP_ID_CH592A ? "CH592A" : "not CH592A");
    LOG("mac %02X:%02X:%02X:%02X:%02X:%02X, vbat %u mV, Fsys %lu Hz", mac[5], mac[4], mac[3], mac[2], mac[1],
        mac[0], battery_mv, GetSysClock());
    log_settings("settings", work);
#endif
}

void ble_config_run(settings_t *settings) {
    work = settings;
    battery_mv = battery_measure_mv(); /* before the radio starts: no RF load on the battery */
    log_diagnostics();

    proto_uuid(PROTO_UUID_SERVICE, uuid_service);
    proto_uuid(PROTO_UUID_CONFIG, uuid_config);
    proto_uuid(PROTO_UUID_STATUS, uuid_status);
    proto_uuid(PROTO_UUID_PING, uuid_ping);
    proto_uuid(PROTO_UUID_TEST, uuid_test);
    proto_uuid(PROTO_UUID_OTA, uuid_ota);
    proto_uuid(PROTO_UUID_BUTTON, uuid_button);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, button_cccd);
    cfg_buttons_init(&buttons, DEBOUNCE_MS, CONFIG_HOLD_MS);
    ota_init(&ota, &flash_ops, slot_running());
    build_adv();

    CH59x_BLEInit();
    HAL_Init();
    GAPRole_PeripheralInit();
    task_id = TMOS_ProcessEventRegister(process_event);

    uint8_t on = TRUE;
    uint16_t adv_int = ADV_INTERVAL;
    GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(on), &on);
    GAPRole_SetParameter(GAPROLE_ADVERT_DATA, sizeof(adv_data), adv_data);
    GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scan_rsp), scan_rsp);
    GAP_SetParamValue(TGAP_DISC_ADV_INT_MIN, adv_int);
    GAP_SetParamValue(TGAP_DISC_ADV_INT_MAX, adv_int);

    uint8_t pair_mode = GAPBOND_PAIRING_MODE_NO_PAIRING, bonding = FALSE;
    GAPBondMgr_SetParameter(GAPBOND_PERI_PAIRING_MODE, sizeof(pair_mode), &pair_mode);
    GAPBondMgr_SetParameter(GAPBOND_PERI_BONDING_ENABLED, sizeof(bonding), &bonding);

    GATT_InitClient(); /* for the MTU request after connecting */
    GATT_RegisterForInd(task_id); /* ATT_MTU_UPDATED_EVENT comes here */
    GGS_AddService(GATT_ALL_SERVICES);
    GATTServApp_AddService(GATT_ALL_SERVICES);
    GGS_SetParameter(GGS_DEVICE_NAME_ATT, GAP_DEVICE_NAME_LEN, device_name);
    GATTServApp_RegisterService(attrs, GATT_NUM_ATTRS(attrs), GATT_MAX_ENCRYPT_KEY_SIZE, &service_cbs);

    tmos_set_event(task_id, EVT_START);
    tmos_set_event(task_id, EVT_BLINK); /* first flash right away: the buttons can be let go */
    tmos_start_task(task_id, EVT_BUTTONS, MS1_TO_SYSTEM_TIME(BUTTONS_MS));
    touch();
    loop();
}
