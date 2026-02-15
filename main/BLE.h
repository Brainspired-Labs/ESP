/******************************************************************************
File Name		: BLE.h
Description		: Ble functions
Author			: Govind Mahesh
Date			: 02/12/2023
Related Files	: 
******************************************************************************/
#ifndef _BLEHANDLER_H_
#define _BLEHANDLER_H_
/* ****************************************INCLUDES************************************************************************* */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_defs.h"
#include "esp_bt_main.h"
#include "esp_gatt_common_api.h"

/* **************************************************MACRO DEFINITIONS******************************************************* */
#define GATTS_NUM_HANDLE_TEST_A 			(4)
#define PROFILE_APP_ID 					    (0)
#define GATTS_DEMO_CHAR_VAL_LEN_MAX         500

/* ************************************************GLOBAL VARIABLES********************************************************** */

/* *************************************************TYPEDEFS**************************************************************** */
typedef enum
{
    BLE_OK,
    BLE_FLASH_INIT_FAIL,
    BLE_CONTROLLER_INIT_FAIL,
    BLE_STACK_INIT_FAIL,
    BLE_EVENT_CREATE_FAIL,
    BLE_FAIL,
}BLE_ERROR;

typedef void (* BleGattCb)(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if, 
				esp_ble_gatts_cb_param_t *param);
typedef void (* BleGapCb)(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param);

/* *************************************FUNCTION PROTOTYPES AND DECLARATIONS*********************************************** */
bool BleControllerInitAndEnable();
bool BleStackInitAndEnable();
bool BleSetMtu();
bool BleRegisterGapCallback(BleGapCb Callback);
bool BleRegisterGattCallback(BleGattCb Callback);
bool BleGattAppRegister(unsigned char ucId);
bool BleGapStartAdvertising();
bool BleGapStopAdvertising();
bool BleSetDeviceName(unsigned char *pucAdvName);
bool BleConfigAdvData();
bool BleCreateService(esp_gatt_if_t GattsIf, esp_gatt_srvc_id_t *pstService_id);
bool BleStartService(unsigned short usServiceHandle);
bool BleAddChar(unsigned short usServiceHandle,  esp_bt_uuid_t  *pstCharuuid, uint8_t ucProperty);
bool BleAddCharDescriptor(unsigned short usServiceHandle, esp_bt_uuid_t* pstDescruuid);
bool BleGattSendResponse(esp_gatt_if_t GattsIf, unsigned short usConnId, unsigned long ulTransId);
bool BleGattClose(esp_gatt_if_t GattsIf, unsigned short usConnId);
BLE_ERROR EnableAndConfigureBle();
#endif