/*
 * ESP32 BLE GATTS — send/receive, feedback, async errors, heartbeat
 * Framework : ESP-IDF
 * Stack     : Bluedroid (esp_gatts_api.h)
 */

#include "string.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_gatt_common_api.h"

/*****UART  */
#include "IPC.h"
#include "driver/uart.h"
#include "pr_uart.h"
#include "string.h"
#include "Json.h"
#include "cJSON.h"

static const char *TAG = "BLE";

/* ── Config ──────────────────────────────────────────────────────────────── */
#define PROFILE_APP_ID      0
#define DEVICE_NAME         "ESP32-BLE"
#define GATTS_NUM_HANDLE    20      /* service + 4 chars + 3 CCCDs */

/* ── 128-bit UUIDs, little-endian ────────────────────────────────────────── */
/* "12345678-1234-1234-1234-123456789abc" */
static const uint8_t SERVICE_UUID[16] = {
    0xbc,0x9a,0x78,0x56, 0x34,0x12, 0x34,0x12,
    0x34,0x12, 0x34,0x12, 0x78,0x56,0x34,0x12
};
/* RX  …9a01  app → ESP32, WRITE */
static const uint8_t RX_UUID[16] = {
    0x01,0x9a,0x78,0x56, 0x34,0x12, 0x34,0x12,
    0x34,0x12, 0x34,0x12, 0x78,0x56,0x34,0x12
};
/* TX  …9a02  ESP32 → app, NOTIFY */
static const uint8_t TX_UUID[16] = {
    0x02,0x9a,0x78,0x56, 0x34,0x12, 0x34,0x12,
    0x34,0x12, 0x34,0x12, 0x78,0x56,0x34,0x12
};
/* ERR …9a03  ESP32 → app, NOTIFY */
static const uint8_t ERR_UUID[16] = {
    0x03,0x9a,0x78,0x56, 0x34,0x12, 0x34,0x12,
    0x34,0x12, 0x34,0x12, 0x78,0x56,0x34,0x12
};
/* HB  …9a04  ESP32 → app NOTIFY + app → ESP32 WRITE (ACK) */
static const uint8_t HB_UUID[16] = {
    0x04,0x9a,0x78,0x56, 0x34,0x12, 0x34,0x12,
    0x34,0x12, 0x34,0x12, 0x78,0x56,0x34,0x12
};

/* Standard 16-bit CCCD UUID */
static const esp_bt_uuid_t CCCD_UUID = {
    .len         = ESP_UUID_LEN_16,
    .uuid.uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG,
};

/* ── GATT handles ─────────────────────────────────────────────────────────── */
static esp_gatt_if_t gatts_if_g   = ESP_GATT_IF_NONE;
static uint16_t      conn_id_g    = 0xFFFF;
static uint16_t      svc_handle_g = 0;
static uint16_t      rx_handle_g  = 0;
static uint16_t      tx_handle_g  = 0;
static uint16_t      err_handle_g = 0;
static uint16_t      hb_handle_g  = 0;

/* ── Runtime state ────────────────────────────────────────────────────────── */
static bool connected_g = false;

/* Sequential characteristic registration state */
typedef enum {
    ADD_RX, ADD_TX, ADD_TX_CCCD,
    ADD_ERR, ADD_ERR_CCCD,
    ADD_HB,  ADD_HB_CCCD,
    ADD_DONE
} add_state_t;
static add_state_t add_state_g = ADD_RX;

/* ── Advertising config ───────────────────────────────────────────────────── */
static uint8_t adv_service_uuid[16];  /* filled at init from SERVICE_UUID */

static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp        = false,
    .include_name        = true,
    .include_txpower     = false,
    .min_interval        = 0x0006,
    .max_interval        = 0x0010,
    .appearance          = 0,
    .manufacturer_len    = 0,
    .p_manufacturer_data = NULL,
    .service_data_len    = 0,
    .p_service_data      = NULL,
    .service_uuid_len    = sizeof(adv_service_uuid),
    .p_service_uuid      = adv_service_uuid,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

static esp_ble_adv_params_t adv_params = {
    .adv_int_min       = 0x20,
    .adv_int_max       = 0x40,
    .adv_type          = ADV_TYPE_IND,
    .own_addr_type     = BLE_ADDR_TYPE_PUBLIC,
    .channel_map       = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

/* ── Helpers ──────────────────────────────────────────────────────────────── */
static void ble_notify(uint16_t handle, const uint8_t *data, size_t len)
{
    if (!connected_g || gatts_if_g == ESP_GATT_IF_NONE) return;
    esp_ble_gatts_send_indicate(gatts_if_g, conn_id_g, handle,
                                len, (uint8_t *)data, false);
}

static void send_feedback(const char *msg)
{
    ble_notify(tx_handle_g, (const uint8_t *)msg, strlen(msg));
    ESP_LOGI(TAG, "[TX] Feedback: %s", msg);
}

/*static void send_stm(const char *msg)
{
    uart_write_task((const char*)msg, strlen((char *)msg),0);
    ESP_LOGI(TAG, "BLEServer.Send_stm: %s", msg);
    
} */  //made as per send_feedback. to remove if the new version works.

static void send_stm(const uint8_t *data, size_t len)
{
    uart_write_task((const char*)data, len, 0);
    ESP_LOGI(TAG, "BLEServer.Send_stm: %.*s", (int)len, data);
}


static void send_error(const char *msg)
{
    ble_notify(err_handle_g, (const uint8_t *)msg, strlen(msg));
    ESP_LOGW(TAG, "[ERR] %s", msg);
}

/* ── Process data received from app (RX characteristic) ──────────────────── */
static void process_rx(const uint8_t *data, size_t len)
{
    ESP_LOGI(TAG, "[RX] Received %d bytes: %.*s", (int)len, (int)len, data);

    /* Build and send feedback — replace with real application logic */
    char reply[128];
    //snprintf(reply, sizeof(reply), "ACK:%.*s", (int)len, data); //sends the exact feedback of the recieved data.
    snprintf(reply, sizeof(reply), "ACK_RECD"); //changed to ACK_RECD
    send_feedback(reply);
    send_stm(data,len);
}

/* ── Next characteristic registration step ────────────────────────────────── */
static void add_next_characteristic(void)
{
    esp_bt_uuid_t uuid = { .len = ESP_UUID_LEN_128 };

    switch (add_state_g) {

    case ADD_RX:
        memcpy(uuid.uuid.uuid128, RX_UUID, 16);
        esp_ble_gatts_add_char(svc_handle_g, &uuid,
            ESP_GATT_PERM_WRITE,
            ESP_GATT_CHAR_PROP_BIT_WRITE,
            NULL, NULL);
        break;

    case ADD_TX:
        memcpy(uuid.uuid.uuid128, TX_UUID, 16);
        esp_ble_gatts_add_char(svc_handle_g, &uuid,
            ESP_GATT_PERM_READ,
            ESP_GATT_CHAR_PROP_BIT_NOTIFY,
            NULL, NULL);
        break;

    case ADD_TX_CCCD: {
        uint8_t cccd_val[2] = {0};
        esp_attr_value_t val = { .attr_max_len = 2, .attr_len = 2, .attr_value = cccd_val };
        esp_ble_gatts_add_char_descr(svc_handle_g,
            (esp_bt_uuid_t *)&CCCD_UUID,
            ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
            &val, NULL);
        break;
    }

    case ADD_ERR:
        memcpy(uuid.uuid.uuid128, ERR_UUID, 16);
        esp_ble_gatts_add_char(svc_handle_g, &uuid,
            ESP_GATT_PERM_READ,
            ESP_GATT_CHAR_PROP_BIT_NOTIFY,
            NULL, NULL);
        break;

    case ADD_ERR_CCCD: {
        uint8_t cccd_val[2] = {0};
        esp_attr_value_t val = { .attr_max_len = 2, .attr_len = 2, .attr_value = cccd_val };
        esp_ble_gatts_add_char_descr(svc_handle_g,
            (esp_bt_uuid_t *)&CCCD_UUID,
            ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
            &val, NULL);
        break;
    }

    case ADD_HB:
        memcpy(uuid.uuid.uuid128, HB_UUID, 16);
        esp_ble_gatts_add_char(svc_handle_g, &uuid,
            ESP_GATT_PERM_WRITE,
            ESP_GATT_CHAR_PROP_BIT_NOTIFY | ESP_GATT_CHAR_PROP_BIT_WRITE,
            NULL, NULL);
        break;

    case ADD_HB_CCCD: {
        uint8_t cccd_val[2] = {0};
        esp_attr_value_t val = { .attr_max_len = 2, .attr_len = 2, .attr_value = cccd_val };
        esp_ble_gatts_add_char_descr(svc_handle_g,
            (esp_bt_uuid_t *)&CCCD_UUID,
            ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
            &val, NULL);
        break;
    }

    case ADD_DONE:
        esp_ble_gatts_start_service(svc_handle_g);
        break;
    }
}

/* ── GAP event handler ────────────────────────────────────────────────────── */
static void gap_event_handler(esp_gap_ble_cb_event_t event,
                               esp_ble_gap_cb_param_t *param)
{
    switch (event) {
    case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
        esp_ble_gap_start_advertising(&adv_params);
        break;
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        if (param->adv_start_cmpl.status != ESP_BT_STATUS_SUCCESS)
            ESP_LOGE(TAG, "Advertising start failed");
        else
            ESP_LOGI(TAG, "Advertising started");
        break;
    default:
        break;
    }
}

/* ── GATTS event handler ──────────────────────────────────────────────────── */
static void gatts_event_handler(esp_gatts_cb_event_t event,
                                 esp_gatt_if_t gatts_if,
                                 esp_ble_gatts_cb_param_t *param)
{
    switch (event) {

    /* ── App registered — create service ─────────────────────────────────── */
    case ESP_GATTS_REG_EVT:
        if (param->reg.status != ESP_GATT_OK) {
            ESP_LOGE(TAG, "GATTS register failed: %d", param->reg.status);
            break;
        }
        gatts_if_g = gatts_if;
        esp_ble_gap_set_device_name(DEVICE_NAME);
        memcpy(adv_service_uuid, SERVICE_UUID, 16);
        esp_ble_gap_config_adv_data(&adv_data);

        esp_gatt_srvc_id_t svc_id = {
            .is_primary = true,
            .id.inst_id = 0,
            .id.uuid.len = ESP_UUID_LEN_128,
        };
        memcpy(svc_id.id.uuid.uuid.uuid128, SERVICE_UUID, 16);
        esp_ble_gatts_create_service(gatts_if, &svc_id, GATTS_NUM_HANDLE);
        break;

    /* ── Service created — start adding characteristics ───────────────────── */
    case ESP_GATTS_CREATE_EVT:
        svc_handle_g = param->create.service_handle;
        add_state_g  = ADD_RX;
        add_next_characteristic();
        break;

    /* ── Characteristic added — save handle, move to next ────────────────── */
    case ESP_GATTS_ADD_CHAR_EVT:
        switch (add_state_g) {
        case ADD_RX:  rx_handle_g  = param->add_char.attr_handle; add_state_g = ADD_TX;       break;
        case ADD_TX:  tx_handle_g  = param->add_char.attr_handle; add_state_g = ADD_TX_CCCD;  break;
        case ADD_ERR: err_handle_g = param->add_char.attr_handle; add_state_g = ADD_ERR_CCCD; break;
        case ADD_HB:  hb_handle_g  = param->add_char.attr_handle; add_state_g = ADD_HB_CCCD;  break;
        default: break;
        }
        add_next_characteristic();
        break;

    /* ── Descriptor added — move to next characteristic ──────────────────── */
    case ESP_GATTS_ADD_CHAR_DESCR_EVT:
        switch (add_state_g) {
        case ADD_TX_CCCD:  add_state_g = ADD_ERR;  break;
        case ADD_ERR_CCCD: add_state_g = ADD_HB;   break;
        case ADD_HB_CCCD:  add_state_g = ADD_DONE; break;
        default: break;
        }
        add_next_characteristic();
        break;

    /* ── Service started ──────────────────────────────────────────────────── */
    case ESP_GATTS_START_EVT:
        ESP_LOGI(TAG, "Service started, handle: %d", param->start.service_handle);
        break;

    /* ── Client connected ─────────────────────────────────────────────────── */
    case ESP_GATTS_CONNECT_EVT:
        connected_g = true;
        conn_id_g   = param->connect.conn_id;
        ESP_LOGI(TAG, "Connected, conn_id=%d", conn_id_g);
        esp_ble_conn_update_params_t conn_params = {
            .latency  = 0,
            .max_int  = 0x20,
            .min_int  = 0x10,
            .timeout  = 400,
        };
        memcpy(conn_params.bda, param->connect.remote_bda, sizeof(esp_bd_addr_t));
        esp_ble_gap_update_conn_params(&conn_params);
        break;

    /* ── Client disconnected ──────────────────────────────────────────────── */
    case ESP_GATTS_DISCONNECT_EVT:
        connected_g = false;
        conn_id_g   = 0xFFFF;
        ESP_LOGI(TAG, "Disconnected — restarting advertising");
        esp_ble_gap_start_advertising(&adv_params);
        break;

    /* ── Write from app ───────────────────────────────────────────────────── */
    case ESP_GATTS_WRITE_EVT: {
        uint16_t handle = param->write.handle;
        uint8_t *data   = param->write.value;
        uint16_t len    = param->write.len;

        if (handle == rx_handle_g) {
            process_rx(data, len);
        } else if (handle == hb_handle_g) {
            if (len == 3 && memcmp(data, "ACK", 3) == 0) {
                ESP_LOGI(TAG, "[HB] ACK received");
            }
        }

        if (param->write.need_rsp) {
            esp_ble_gatts_send_response(gatts_if, param->write.conn_id,
                param->write.trans_id, ESP_GATT_OK, NULL);
        }
        break;
    }

    /* ── MTU negotiated ───────────────────────────────────────────────────── */
    case ESP_GATTS_MTU_EVT:
        ESP_LOGI(TAG, "MTU set to %d", param->mtu.mtu);
        break;

    default:
        break;
    }
}

/* ── Fault flag decode table ──────────────────────────────────────────────── */
static const struct { uint32_t bit; const char *name; } s_fault_map[] = {
    { 0x001, "overcurrent"    },
    { 0x002, "undercurrent"   },
    { 0x004, "overvoltage"    },
    { 0x008, "undervoltage"   },
    { 0x010, "impedance_high" },
    { 0x020, "impedance_low"  },
    { 0x040, "driver_error"   },
};

/* ── Public: parse STM32 heartbeat and forward to app ────────────────────── */
/*
 * Packet format (newline-terminated, every 500 ms from STM32 CM4):
 *   {"hb":<n>,"I":<mA>,"V":<mV>,"T":<deci-°C>,"S":<0-3>,"F":<flags>}
 *
 *   hb  rolling counter (STM32 own sequence)
 *   I   current mA      V  voltage mV
 *   T   temperature in tenths of °C  (251 = 25.1 °C)
 *   S   0=IDLE 1=RUNNING 2=FAULT 3=SAFE_STATE
 *   F   fault bitmask — see s_fault_map above
 *
 * Returns true when a valid packet was processed (uart_read_task uses this
 * to reset its heartbeat timeout watchdog).
 */
bool ble_forward_stm_data(const char *line, size_t len)
{
    static uint32_t   s_rx_count = 0;
    static const char *const STATE_NAME[] = {"IDLE","RUNNING","FAULT","SAFE_STATE"};

    cJSON *root = cJSON_Parse(line);
    if (!root) {
        ESP_LOGW(TAG, "[STM-RX] JSON parse failed: %.*s", (int)len, line);
        return false;
    }

    /* Identify packet by the rolling-counter key */
    const cJSON *j_hb = cJSON_GetObjectItemCaseSensitive(root, "hb");
    if (!cJSON_IsNumber(j_hb)) {
        cJSON_Delete(root);
        return false;
    }

    const cJSON *j_I = cJSON_GetObjectItemCaseSensitive(root, "I");
    const cJSON *j_V = cJSON_GetObjectItemCaseSensitive(root, "V");
    const cJSON *j_T = cJSON_GetObjectItemCaseSensitive(root, "T");
    const cJSON *j_S = cJSON_GetObjectItemCaseSensitive(root, "S");
    const cJSON *j_F = cJSON_GetObjectItemCaseSensitive(root, "F");

    uint32_t hb    = (uint32_t)j_hb->valuedouble;
    int32_t  I_mA  = cJSON_IsNumber(j_I) ? (int32_t)j_I->valuedouble : 0;
    int32_t  V_mV  = cJSON_IsNumber(j_V) ? (int32_t)j_V->valuedouble : 0;
    int32_t  T_dc  = cJSON_IsNumber(j_T) ? (int32_t)j_T->valuedouble : 0;
    uint32_t state = cJSON_IsNumber(j_S) ? (uint32_t)j_S->valuedouble : 0;
    uint32_t fault = cJSON_IsNumber(j_F) ? (uint32_t)j_F->valuedouble : 0;

    /* Temperature: split into integer and unsigned fractional digit */
    int32_t T_int  =  T_dc / 10;
    int32_t T_frac = (T_dc < 0 ? -T_dc : T_dc) % 10;

    const char *state_str = (state <= 3) ? STATE_NAME[state] : "UNKNOWN";

    s_rx_count++;
    ESP_LOGI(TAG, "[STM-HB stm=%"PRIu32" esp=#%"PRIu32"] "
                  "state=%-10s  F=0x%03"PRIx32"  "
                  "I=%"PRId32"mA  V=%"PRId32"mV  T=%"PRId32".%"PRId32"C",
             hb, s_rx_count, state_str, fault, I_mA, V_mV, T_int, T_frac);

    /* Decode and log individual fault flags when any are set */
    if (fault != 0U) {
        char fault_str[96] = {0};
        for (size_t i = 0; i < sizeof(s_fault_map)/sizeof(s_fault_map[0]); i++) {
            if (fault & s_fault_map[i].bit) {
                if (fault_str[0]) strncat(fault_str, "|", sizeof(fault_str) - strlen(fault_str) - 1);
                strncat(fault_str, s_fault_map[i].name, sizeof(fault_str) - strlen(fault_str) - 1);
            }
        }
        ESP_LOGW(TAG, "[STM-FAULT] 0x%03"PRIx32" → %s", fault, fault_str);

        char err[80];
        snprintf(err, sizeof(err), "F:0x%03"PRIx32"(%s)", fault, fault_str);
        send_error(err);
    }

    /* Forward raw packet to app via TX characteristic */
    ble_notify(tx_handle_g, (const uint8_t *)line, len);

    cJSON_Delete(root);
    return true;
}

/* ── Public: send heartbeat to app ───────────────────────────────────────── */
void ble_send_heartbeat(void)
{
    ble_notify(hb_handle_g, (const uint8_t *)"HB", 2);
    ESP_LOGI(TAG, "[HB] Sent heartbeat");
}

/* ── Public: NVS init — call once before ble_server_init() ───────────────── */
esp_err_t ble_nvs_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    return ret;
}

/* ── Public: BLE server init — call after ble_nvs_init() ─────────────────── */
esp_err_t ble_server_init(void)
{
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_ble_gap_register_callback(gap_event_handler));
    ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gatts_event_handler));
    ESP_ERROR_CHECK(esp_ble_gatts_app_register(PROFILE_APP_ID));
    ESP_ERROR_CHECK(esp_ble_gatt_set_local_mtu(500));

    return ESP_OK;
}
