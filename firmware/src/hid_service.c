#include "hid_service.h"
#include "HAL.h" /* not "CONFIG.h": on macOS that name finds our src/config.h */
#include "battservice.h"
#include "hiddev.h"

/* ---- report maps ---- */
#define KEYBOARD_COLLECTION                                                                                    \
    0x05, 0x01,       /* Usage Page (Generic Desktop) */                                                       \
        0x09, 0x06,   /* Usage (Keyboard) */                                                                   \
        0xA1, 0x01,   /* Collection (Application) */                                                           \
        0x85, HID_RPT_ID_KEYBOARD, /* Report ID */                                                             \
        0x05, 0x07,   /* Usage Page (Key Codes) */                                                             \
        0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, /* modifiers */   \
        0x95, 0x01, 0x75, 0x08, 0x81, 0x01,                                                 /* reserved */    \
        0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00, /* 6 keys */      \
        0xC0

#define CONSUMER_COLLECTION                                                                                    \
    0x05, 0x0C,       /* Usage Page (Consumer) */                                                              \
        0x09, 0x01,   /* Usage (Consumer Control) */                                                           \
        0xA1, 0x01,   /* Collection (Application) */                                                           \
        0x85, HID_RPT_ID_CONSUMER, /* Report ID */                                                             \
        0x15, 0x00, 0x26, 0xFF, 0x03, /* Logical 0..0x3FF */                                                   \
        0x19, 0x00, 0x2A, 0xFF, 0x03, /* Usage 0..0x3FF */                                                     \
        0x75, 0x10, 0x95, 0x01, 0x81, 0x00, /* one 16-bit usage, Input (Data, Array) */                        \
        0xC0

static const uint8_t map_keyboard[] = {KEYBOARD_COLLECTION, CONSUMER_COLLECTION};
static const uint8_t map_remote[] = {CONSUMER_COLLECTION};

uint16_t hidReportMapLen; /* read by hiddev.c */
uint8_t hidProtocolMode = HID_PROTOCOL_MODE_REPORT; /* read and written by hiddev.c */

/* ---- attributes (as hidconsumerservice.c; the keyboard report last, so "remote" registers without it) ---- */
static const uint8_t hidServUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(HID_SERV_UUID), HI_UINT16(HID_SERV_UUID)};
static const uint8_t hidInfoUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(HID_INFORMATION_UUID), HI_UINT16(HID_INFORMATION_UUID)};
static const uint8_t hidReportMapUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(REPORT_MAP_UUID), HI_UINT16(REPORT_MAP_UUID)};
static const uint8_t hidControlPointUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(HID_CTRL_PT_UUID), HI_UINT16(HID_CTRL_PT_UUID)};
static const uint8_t hidReportUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(REPORT_UUID), HI_UINT16(REPORT_UUID)};
static const uint8_t hidProtocolModeUUID[ATT_BT_UUID_SIZE] = {LO_UINT16(PROTOCOL_MODE_UUID),
                                                              HI_UINT16(PROTOCOL_MODE_UUID)};

static const uint8_t hidInfo[HID_INFORMATION_LEN] = {LO_UINT16(0x0111), HI_UINT16(0x0111), 0x00,
                                                     HID_FLAGS_REMOTE_WAKE};
static const gattAttrType_t hidService = {ATT_BT_UUID_SIZE, hidServUUID};
static uint16_t include = GATT_INVALID_HANDLE;
static uint8_t hidInfoProps = GATT_PROP_READ;
static uint8_t hidReportMapProps = GATT_PROP_READ;
static uint8_t hidExtReportRefDesc[ATT_BT_UUID_SIZE] = {LO_UINT16(BATT_LEVEL_UUID), HI_UINT16(BATT_LEVEL_UUID)};
static uint8_t hidControlPointProps = GATT_PROP_WRITE_NO_RSP;
static uint8_t hidControlPoint;
static uint8_t hidProtocolModeProps = GATT_PROP_READ | GATT_PROP_WRITE_NO_RSP;

static uint8_t consumerProps = GATT_PROP_READ | GATT_PROP_NOTIFY;
static uint8_t consumerValue;
static gattCharCfg_t consumerCCCD[GATT_MAX_NUM_CONN];
static uint8_t consumerRef[HID_REPORT_REF_LEN] = {HID_RPT_ID_CONSUMER, HID_REPORT_TYPE_INPUT};

static uint8_t keyboardProps = GATT_PROP_READ | GATT_PROP_NOTIFY;
static uint8_t keyboardValue;
static gattCharCfg_t keyboardCCCD[GATT_MAX_NUM_CONN];
static uint8_t keyboardRef[HID_REPORT_REF_LEN] = {HID_RPT_ID_KEYBOARD, HID_REPORT_TYPE_INPUT};

static gattAttribute_t attrs[] = {
    {{ATT_BT_UUID_SIZE, primaryServiceUUID}, GATT_PERMIT_READ, 0, (uint8_t *)&hidService},
    {{ATT_BT_UUID_SIZE, includeUUID}, GATT_PERMIT_READ, 0, (uint8_t *)&include},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &hidInfoProps},
    {{ATT_BT_UUID_SIZE, hidInfoUUID}, GATT_PERMIT_ENCRYPT_READ, 0, (uint8_t *)hidInfo},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &hidControlPointProps},
    {{ATT_BT_UUID_SIZE, hidControlPointUUID}, GATT_PERMIT_ENCRYPT_WRITE, 0, &hidControlPoint},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &hidProtocolModeProps},
    {{ATT_BT_UUID_SIZE, hidProtocolModeUUID}, GATT_PERMIT_ENCRYPT_READ | GATT_PERMIT_ENCRYPT_WRITE, 0, &hidProtocolMode},
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &hidReportMapProps},
    {{ATT_BT_UUID_SIZE, hidReportMapUUID}, GATT_PERMIT_ENCRYPT_READ, 0, NULL}, /* map set in hid_service_add */
    {{ATT_BT_UUID_SIZE, extReportRefUUID}, GATT_PERMIT_READ, 0, hidExtReportRefDesc},
    /* consumer input report */
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &consumerProps},
    {{ATT_BT_UUID_SIZE, hidReportUUID}, GATT_PERMIT_ENCRYPT_READ, 0, &consumerValue},
    {{ATT_BT_UUID_SIZE, clientCharCfgUUID}, GATT_PERMIT_READ | GATT_PERMIT_ENCRYPT_WRITE, 0, (uint8_t *)consumerCCCD},
    {{ATT_BT_UUID_SIZE, reportRefUUID}, GATT_PERMIT_READ, 0, consumerRef},
    /* keyboard input report: only for the kind "keyboard" */
    {{ATT_BT_UUID_SIZE, characterUUID}, GATT_PERMIT_READ, 0, &keyboardProps},
    {{ATT_BT_UUID_SIZE, hidReportUUID}, GATT_PERMIT_ENCRYPT_READ, 0, &keyboardValue},
    {{ATT_BT_UUID_SIZE, clientCharCfgUUID}, GATT_PERMIT_READ | GATT_PERMIT_ENCRYPT_WRITE, 0, (uint8_t *)keyboardCCCD},
    {{ATT_BT_UUID_SIZE, reportRefUUID}, GATT_PERMIT_READ, 0, keyboardRef},
};
enum {
    IDX_INCLUDE = 1,
    IDX_REPORT_MAP = 9,
    IDX_CONSUMER = 12,
    IDX_CONSUMER_CCCD = 13,
    IDX_KEYBOARD = 16,
    IDX_KEYBOARD_CCCD = 17,
    KEYBOARD_ATTRS = 4,
};

static gattServiceCBs_t service_cbs = {HidDev_ReadAttrCB, HidDev_WriteAttrCB, NULL};
static hidRptMap_t reports[3];
static hid_kind_t service_kind;

void hid_service_add(hid_kind_t kind) {
    bool kbd = kind == HID_KIND_KEYBOARD;
    service_kind = kind;
    attrs[IDX_REPORT_MAP].pValue = (uint8_t *)(kbd ? map_keyboard : map_remote);
    hidReportMapLen = kbd ? sizeof(map_keyboard) : sizeof(map_remote);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, consumerCCCD);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, keyboardCCCD);
    GATTServApp_RegisterService(attrs, GATT_NUM_ATTRS(attrs) - (kbd ? 0 : KEYBOARD_ATTRS), GATT_MAX_ENCRYPT_KEY_SIZE,
                                &service_cbs);
    Batt_GetParameter(BATT_PARAM_SERVICE_HANDLE, &GATT_INCLUDED_HANDLE(attrs, IDX_INCLUDE));

    uint8_t n = 0;
    reports[n++] = (hidRptMap_t){.handle = attrs[IDX_CONSUMER].handle, .cccdHandle = attrs[IDX_CONSUMER_CCCD].handle,
                                 .id = HID_RPT_ID_CONSUMER, .type = HID_REPORT_TYPE_INPUT,
                                 .mode = HID_PROTOCOL_MODE_REPORT};
    if (kbd)
        reports[n++] = (hidRptMap_t){.handle = attrs[IDX_KEYBOARD].handle,
                                     .cccdHandle = attrs[IDX_KEYBOARD_CCCD].handle, .id = HID_RPT_ID_KEYBOARD,
                                     .type = HID_REPORT_TYPE_INPUT, .mode = HID_PROTOCOL_MODE_REPORT};
    Batt_GetParameter(BATT_PARAM_BATT_LEVEL_IN_REPORT, &reports[n++]);
    HidDev_RegisterReports(n, reports);
}

bool hid_service_ready(uint16_t conn_handle) {
    gattCharCfg_t *cccd = service_kind == HID_KIND_KEYBOARD ? keyboardCCCD : consumerCCCD;
    return (GATTServApp_ReadCharCfg(conn_handle, cccd) & GATT_CLIENT_CFG_NOTIFY) != 0;
}
