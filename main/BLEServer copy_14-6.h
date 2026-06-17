/******************************************************************************
File Name		: BLEServer.h
Description		: Ble functions
Author			: Govind Mahesh
Date			: 02/12/2023
Related Files	: 
******************************************************************************/

#ifndef BLE_SERVER_H
#define BLE_SERVER_H

void ble_server_init(void);

// Send JSON to a given characteristic (index from enum in BLEServer.c)
void ble_send_json(int idx, const char *msg);

// Expose indexes for 5 characteristics

    // IDX_CHAR_MAIN_JSON_FROM_APP,
    // IDX_CHAR_VAL_MAIN_JSON_FROM_APP,
    // IDX_CHAR_CFG_MAIN_JSON_FROM_APP,

enum {
    IDX_SVC,

    IDX_CHAR_MAIN_JSON_FROM_APP,
    IDX_CHAR_VAL_MAIN_JSON_FROM_APP,
    IDX_CHAR_CFG_MAIN_JSON_FROM_APP,
    
    IDX_CHAR_CURRENT,
    IDX_CHAR_VAL_CURRENT,
    IDX_CHAR_CFG_CURRENT,

    IDX_CHAR_VOLTAGE,
    IDX_CHAR_VAL_VOLTAGE,
    IDX_CHAR_CFG_VOLTAGE,

    IDX_CHAR_FREQ,
    IDX_CHAR_VAL_FREQ,
    IDX_CHAR_CFG_FREQ,

    IDX_CHAR_LFREQ,
    IDX_CHAR_VAL_LFREQ,
    IDX_CHAR_CFG_LFREQ,

    IDX_CHAR_RFREQ,
    IDX_CHAR_VAL_RFREQ,
    IDX_CHAR_CFG_RFREQ,

    HRS_IDX_NB,
};

#endif

void write_to_display(char *current, char *frequency);



/*  // OLD 10-9-25
#ifndef _BLE_SERVER_
#define _BLE_DERVER_

#include <stdbool.h>
#include <stdint.h>


bool InitBle();
static void init_ble_json();
void write_to_display(char *current, char *frequency);
bool UpdateResponseChara(char *pcData, uint32_t ulLen, uint8_t index);
//bool SendNotifications(uint8_t *pcData, uint32_t ulLen, esp_ble_gatts_cb_param_t *param);
//void handle_gatts_write_event(esp_gatt_if_t gatts_if, esp_ble_gatts_cb_param_t *param, int att_desc, int att_value);
bool GetDeviceId(char *pcID);
#endif */