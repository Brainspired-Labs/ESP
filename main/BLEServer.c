#include <stdio.h>
//#include <string.h>
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_system.h"
//#include "esp_gap_ble_api.h"
//#include "esp_gatts_api.h"
#include "esp_bt.h"
//#include "esp_bt_main.h"
//#include "esp_gatt_common_api.h"


//from old
#include "BLEServer.h" //purposeful error by mit
#include "esp_bt_device.h"
#include "IPC.h"
#include "BLE.h"
#include "driver/uart.h"
#include "pr_uart.h"
#include "string.h"
#include "Json.h"
#include "esp_mac.h"
#include "string.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_defs.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gatt_common_api.h"


#define DEVICE_NAME "Guru"
static const char *TAG = "BLE_Guru";

// Connection info
static uint16_t g_conn_id = 0xFFFF;
static esp_gatt_if_t g_gatts_if = 0;
static bool g_notify_enabled[5] = {false}; // one per characteristic
static bool g_notify_enabled_current = false;

//JSON
#define MAX_JSON_BUFFER_SIZE 1024
int len=0;
char *jsonBuffer = NULL;  // Pointer to dynamically allocated buffer
char *print_jsonBuffer=NULL;
size_t jsonBufferIndex = 0; // Current index in the buffer
bool isJsonComplete = false; // Flag to indicate JSON completion
static uint16_t char_handle;

//char *current = NULL;
char current[30] = {0};
char voltage[30] = {0};
char frequency[30] = {0};

// UUIDs
static uint16_t primary_service_uuid        = ESP_GATT_UUID_PRI_SERVICE;
static uint16_t character_declaration_uuid  = ESP_GATT_UUID_CHAR_DECLARE;
static uint16_t client_char_config_uuid     = ESP_GATT_UUID_CHAR_CLIENT_CONFIG;

static const uint16_t GURU_SERVICE_UUID = 0x00FF;
static const uint16_t UUID_MAIN_JSON_FROM_APP = 0x1001;
static const uint16_t UUID_CURRENT      = 0x1002;
static const uint16_t UUID_VOLTAGE      = 0x1003;
static const uint16_t UUID_FREQUENCY    = 0x1004;
static const uint16_t UUID_LFREQ        = 0x1005;
static const uint16_t UUID_RFREQ        = 0x1006;

static const uint8_t char_prop_rw_notify = ESP_GATT_CHAR_PROP_BIT_READ |
                                           ESP_GATT_CHAR_PROP_BIT_WRITE |
                                           ESP_GATT_CHAR_PROP_BIT_NOTIFY;

// Attribute table
static esp_gatts_attr_db_t gatt_db[HRS_IDX_NB] = {
    // Service Declaration
    [IDX_SVC] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&primary_service_uuid,
    ESP_GATT_PERM_READ, sizeof(uint16_t), sizeof(GURU_SERVICE_UUID), (uint8_t *)&GURU_SERVICE_UUID}},

    // ───── MAIN_JSON_FROM_APP ─────
    [IDX_CHAR_MAIN_JSON_FROM_APP] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_MAIN_JSON_FROM_APP] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_MAIN_JSON_FROM_APP,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_MAIN_JSON_FROM_APP] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},

    // ───── CURRENT ─────
    [IDX_CHAR_CURRENT] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_CURRENT] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_CURRENT,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_CURRENT] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},

    // ───── VOLTAGE ─────
    [IDX_CHAR_VOLTAGE] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_VOLTAGE] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_VOLTAGE,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_VOLTAGE] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},

    // ───── FREQUENCY ─────
    [IDX_CHAR_FREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_FREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_FREQUENCY,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_FREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},

    // ───── L_FREQUENCY ─────
    [IDX_CHAR_LFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_LFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_LFREQ,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_LFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},

    // ───── R_FREQUENCY ─────
    [IDX_CHAR_RFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&character_declaration_uuid,
    ESP_GATT_PERM_READ, sizeof(uint8_t), sizeof(char_prop_rw_notify), (uint8_t *)&char_prop_rw_notify}},
    [IDX_CHAR_VAL_RFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&UUID_RFREQ,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, 512, 0, NULL}},
    [IDX_CHAR_CFG_RFREQ] =
    {{ESP_GATT_AUTO_RSP}, {ESP_UUID_LEN_16, (uint8_t *)&client_char_config_uuid,
    ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE, sizeof(uint16_t), 0, NULL}},
};

static uint16_t guru_handle_table[HRS_IDX_NB];

// ────────── Send Notification ──────────
void ble_send_json(int idx, const char *msg) {
    if (g_conn_id == 0xFFFF) {
        ESP_LOGW(TAG, "No client connected");
        return;
    }

    int char_idx = -1;
    if (idx == IDX_CHAR_VAL_MAIN_JSON_FROM_APP)   char_idx = 0;
    if (idx == IDX_CHAR_VAL_CURRENT)   char_idx = 1;
    if (idx == IDX_CHAR_VAL_VOLTAGE)   char_idx = 2;
    if (idx == IDX_CHAR_VAL_FREQ)      char_idx = 3;
    if (idx == IDX_CHAR_VAL_LFREQ)     char_idx = 4;
    if (idx == IDX_CHAR_VAL_RFREQ)     char_idx = 5;

    /*if (char_idx < 0 || !g_notify_enabled[char_idx]) {
        ESP_LOGW(TAG, "Notifications not enabled for idx=%d", idx);
        return;
    }*/ //original chatgpt for all notifications.

    if (char_idx < 0 || !g_notify_enabled_current) {
        ESP_LOGW(TAG, "Notifications not enabled for idx=%d", idx);
        return;
    }

    esp_err_t ret = esp_ble_gatts_send_indicate(
        g_gatts_if, g_conn_id, guru_handle_table[idx],
        strlen(msg), (uint8_t *)msg, false);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Notification on idx=%d: %s, guru_handle_table[idx]: %d", idx, msg, guru_handle_table[idx]);
    } else {
        ESP_LOGE(TAG, "Failed to send: %s", esp_err_to_name(ret));
    }
}

// ────────── GAP events ──────────
static esp_ble_adv_params_t adv_params = {
    .adv_int_min        = 0x20,
    .adv_int_max        = 0x40,
    .adv_type           = ADV_TYPE_IND,
    .own_addr_type      = BLE_ADDR_TYPE_PUBLIC,
    .channel_map        = ADV_CHNL_ALL,
    .adv_filter_policy  = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp = false,
    .include_name = true,
    .include_txpower = true,
    .service_uuid_len = 2,
    .p_service_uuid = (uint8_t *)&GURU_SERVICE_UUID,
    .flag = ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT,
};

static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
    switch (event) {
    case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
        esp_ble_gap_start_advertising(&adv_params);
        break;
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
         if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
            ESP_LOGI(TAG, "Advertising started successfully");
        } else {
            ESP_LOGE(TAG, "Advertising start failed: %d", param->adv_start_cmpl.status);
        }
        break;
    default:
        break;
    }
}

// ────────── GATT events ──────────
static void gatts_event_handler(esp_gatts_cb_event_t event,
                                esp_gatt_if_t gatts_if,
                                esp_ble_gatts_cb_param_t *param) {
    switch (event) {
    case ESP_GATTS_REG_EVT:
        ESP_LOGI(TAG, "Register App, set device name");
        esp_ble_gap_set_device_name(DEVICE_NAME);
        
        //esp_ble_gap_config_adv_data(&adv_data);

        // Configure adv data
        
        // esp_err_t ret = esp_ble_gap_config_adv_data(&adv_data);
        // if (ret != ESP_OK) {
        //     ESP_LOGE(TAG, "Failed to config adv data: %s", esp_err_to_name(ret));
        // }

        esp_ble_gap_start_advertising(&adv_params);

        esp_ble_gatts_create_attr_tab(gatt_db, gatts_if, HRS_IDX_NB, 0);
        break;

    case ESP_GATTS_CREAT_ATTR_TAB_EVT:
        if (param->add_attr_tab.status == ESP_GATT_OK) {
            memcpy(guru_handle_table, param->add_attr_tab.handles, sizeof(guru_handle_table));
            esp_ble_gatts_start_service(guru_handle_table[IDX_SVC]);
            ESP_LOGI(TAG, "Service started with 5 characteristics");
        }
        break;

    case ESP_GATTS_CONNECT_EVT:
        g_conn_id = param->connect.conn_id;
        g_gatts_if = gatts_if;
        ESP_LOGI(TAG, "Client connected, conn_id=%d", g_conn_id);
        break;

    case ESP_GATTS_DISCONNECT_EVT:
        ESP_LOGI(TAG, "Client disconnected");
        g_conn_id = 0xFFFF;
        memset(g_notify_enabled, 0, sizeof(g_notify_enabled));  // clear nofifications on everything.
        g_notify_enabled_current=false;
        esp_ble_gap_start_advertising(&adv_params);
        break;

    case ESP_GATTS_WRITE_EVT: {
        ESP_LOGI(TAG, "Write handle=%d, len=%d", param->write.handle, param->write.len);

        // Find which characteristic. original from chatgpt
       /* for (int i = 0; i < 5; i++) {
            int cfg_idx, val_idx;
            if (i == 0) { cfg_idx = IDX_CHAR_CFG_MAIN_JSON_FROM_APP; val_idx = IDX_CHAR_VAL_MAIN_JSON_FROM_APP; }
            if (i == 1) { cfg_idx = IDX_CHAR_CFG_CURRENT; val_idx = IDX_CHAR_VAL_CURRENT; }
            if (i == 2) { cfg_idx = IDX_CHAR_CFG_VOLTAGE; val_idx = IDX_CHAR_VAL_VOLTAGE; }
            if (i == 3) { cfg_idx = IDX_CHAR_CFG_FREQ;    val_idx = IDX_CHAR_VAL_FREQ; }
            if (i == 4) { cfg_idx = IDX_CHAR_CFG_LFREQ;   val_idx = IDX_CHAR_VAL_LFREQ; }
            if (i == 5) { cfg_idx = IDX_CHAR_CFG_RFREQ;   val_idx = IDX_CHAR_VAL_RFREQ; }

            if (param->write.handle == guru_handle_table[cfg_idx]) {
                g_notify_enabled[i] = (param->write.len == 2 && param->write.value[0] == 0x01);
                ESP_LOGI(TAG, "Notifications1 %s for char %d", g_notify_enabled[i] ? "ENABLED" : "DISABLED", i);
            }

        printf("\nval_idx: %d, cfg_idx: %d, i: %d \n",val_idx, cfg_idx, i);
            if (param->write.handle == guru_handle_table[val_idx]) {
                char buf[128];
                memset(buf, 0, sizeof(buf));
                memcpy(buf, param->write.value,
                       param->write.len > sizeof(buf)-1 ? sizeof(buf)-1 : param->write.len);
                ESP_LOGI(TAG, "Received JSON on char %d: %s", i, buf);

                // Send ack
                //ble_send_json(val_idx, "{\"ack\":10}");
                ble_send_json(IDX_CHAR_VAL_CURRENT, "{\"ack_curr\":10}"); //send data to android
            }
        } */


        int cfg_idx, val_idx; //this is for single characteristic sending data (current)
        if (param->write.handle == guru_handle_table[IDX_CHAR_CFG_CURRENT]) {
                g_notify_enabled_current = (param->write.len == 2 && param->write.value[0] == 0x01);
                ESP_LOGI(TAG, "Notifications %s for MAIN_JSON_FROM_APP", g_notify_enabled_current ? "ENABLED" : "DISABLED");
                len=0;
                jsonBufferIndex=0;
                return;
            } else {
                printf("\nin else of Notifications check");
                //break;
            } 
        
        
            len = param->write.len;  //get length of the recieved data.
            //printf("Param value: %s, len: %d,jsonBufferIndex: %d\n\r",param->write.value, len,jsonBufferIndex);
             printf("\nabove Param value");

             //check for values especially when the device is connected.
             if ((len<=3) && (jsonBufferIndex<8)) { 
              //printf("small length & jsonBufferIndex: %d,%d",len,jsonBufferIndex);
              printf("small length");
              return;
              jsonBufferIndex=0;
              memset(jsonBuffer, 0, MAX_JSON_BUFFER_SIZE);
              
                return;
             } 
             printf("\nafter small length check");
              /* BUFFER INCOMING DATA*/
            char *temp_str=(char *) param->write.value;
            
            
            // check for buffer overflow
    if (jsonBufferIndex + len >= MAX_JSON_BUFFER_SIZE) {
       printf("\nBuffer overflow, received data exceeds buffer size\n");
        return;
    }

    

    printf("b4 memcpy value: %s, len: %d,temp_str: %s\n",param->write.value,len, temp_str);
memcpy(&jsonBuffer[jsonBufferIndex], param->write.value, len);
    printf("\n len: %d\n",len);
    jsonBufferIndex += len;
    printf("b4 null:%s\n",jsonBuffer);
    //jsonBuffer[jsonBufferIndex] = '\0'; // Null-terminate the string
    printf("temp str:%s\n",temp_str);
    printf("after null:%s\n",jsonBuffer);
    printf("after null index:%d\n",jsonBufferIndex);

    // Check for JSON completion 
    if (jsonBuffer[0] == '{' && jsonBuffer[jsonBufferIndex - 1] == '}') {
        isJsonComplete = true;
        jsonBuffer[jsonBufferIndex] = '\0';
        // jsonBufferIndex=0;
    }
float cur_json=0;
float freq_json=0;
 // PARSE & send THE JSON STRING
         if (isJsonComplete==true) {
            printf("\n jsoncomplete\n");
            ParseRcvdData(jsonBuffer,"L", STRING, strlen(jsonBuffer), current);
            //cur_json = strtof(current, NULL); 
            ParseRcvdData(jsonBuffer,"N", STRING, strlen(jsonBuffer), frequency);
           // freq_json = strtof(frequency, NULL);
            
            printf("\nPARSED_current %s\n\r",current);
            printf("\nPARSED_freq %s\n\r",frequency);
    
            //send json to stm.
            printf("\nfinal string:%s\n",jsonBuffer);
            
            // test string to test UART.
            /*char teststring[]={"Mitesh"};               
            char teststring[]="{\"C\":\"5\"}\n";
            uart_write_task((const char*)teststring, strlen(teststring),0); //write a test string*/

            // send JSON to STM.
            uart_write_task((const char*)jsonBuffer, strlen((char *)jsonBuffer),0); //main working
            
            write_to_display(current, frequency);

            isJsonComplete = false;          
            jsonBufferIndex=0;
            memset(jsonBuffer, 0, MAX_JSON_BUFFER_SIZE);      
                     
            //send_indication - ack back
           // ble_send_json(IDX_CHAR_VAL_CURRENT, "Received JSON by Mit"); //send data to android
        }

         

        

        break;
    }

    default:
        break;
    
    }
}

void ble_server_init(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
 
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    esp_ble_gatts_register_callback(gatts_event_handler);
    esp_ble_gap_register_callback(gap_event_handler);
    esp_ble_gatts_app_register(0);
     jsonBuffer = malloc(MAX_JSON_BUFFER_SIZE);
    if (!jsonBuffer) {
        printf("Failed to allocate jsonBuffer!\n");
        return;
    }
    printf("allocated jsonBuffer!\n");
}

void write_to_display(char *current_disp, char *frequency_disp) {
const char name[]="NAME:AA";
const char *name1="NAME:BB";
const char curr[]="CUR:3";
const char freq[]="FREQ:20";
char buffer[20];
char *jsonBuffer1 = "\nNAME:Mitesh\n";
//char *jsonBuffer2 = "CUR:5\n";
char *jsonBuffer2 = malloc(20);
//char *jsonBuffer3 = "FREQ:5 hz\n"; //WORKING
char *jsonBuffer3 = malloc(20);

sprintf(jsonBuffer2, "CUR:%s mA\n", current_disp);
sprintf(jsonBuffer3, "FREQ:%s Hz\n", frequency_disp);

 uart_write_task((const char*)jsonBuffer1, strlen((char *)jsonBuffer1),1); //mit test
uart_write_task((const char*)jsonBuffer2, strlen((char *)jsonBuffer2),1); //mit test
uart_write_task((const char*)jsonBuffer3, strlen((char *)jsonBuffer3),1); //mit test

free(jsonBuffer2);
free(jsonBuffer3);
// uart_write_task(name, strlen(name),1);    
//uart_write_task(name1, strlen(name1),1);
//uart_write_task((const char*)curr, strlen(curr),1);
//uart_write_task(curr, strlen(curr),1);
//uart_write_task((const char*)freq, strlen(freq),1);
}
