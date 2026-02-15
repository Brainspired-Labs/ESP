/******************************************************************************
File Name		: BLE.c
Description		: Bluetooth functions
Author			: Govind Mahesh
Date			: 02/12/2024
Related Files	: Common.h
******************************************************************************/

/* ****************************************INCLUDES************************************************************************* */
#include "BLE.h"

/* ****************************************LOCAL TYPES*********************************************************************** */ 


/* **************************************GLOBAL VARIABLES******************************************************************** */

static unsigned char pucAttributeValue[] = {0x11, 0x22, 0x33};
static esp_gatt_char_prop_t stPropertyA = 0;

static esp_attr_value_t stAttributeValue =
{
	.attr_max_len = GATTS_DEMO_CHAR_VAL_LEN_MAX,
	.attr_len     = sizeof(pucAttributeValue),
	.attr_value   = pucAttributeValue,
};

static unsigned char pucAdvServiceuuid[32] = {
	0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00, 0xEE, 0x00, 0x00, 0x00,
	0xfb, 0x34, 0x9b, 0x5f, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00,
};

static esp_ble_adv_params_t stBleAdvParams =
{
	.adv_int_min = 0x20,
	.adv_int_max = 0x40,
	.adv_type = ADV_TYPE_IND,
	.own_addr_type  = BLE_ADDR_TYPE_PUBLIC,
	.channel_map = ADV_CHNL_ALL,
	.adv_filter_policy  = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

static esp_ble_adv_data_t stAdvData = {
	
	.set_scan_rsp = false,
	.include_name = true,
	.include_txpower = false,
	.min_interval = 0x0006, //slave connection min interval, Time = min_interval * 1.25 msec
	.max_interval = 0x0010, //slave connection max interval, Time = max_interval * 1.25 msec
	.appearance = 0x00,
	.manufacturer_len = 0, 
	.p_manufacturer_data =  NULL,
	.service_data_len = 0,
	.p_service_data = NULL,
	.service_uuid_len = sizeof(pucAdvServiceuuid),
	.p_service_uuid = pucAdvServiceuuid,
	.flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

/* ********************************FUNCTION DECLARATIONS*********************************************************************/

/*-----------------------------------------------------------------------------
Purpose : Controller init and enable
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleControllerInitAndEnable()
{
	bool bRetVal = false;
	esp_bt_controller_config_t stBtDefaultConfig = BT_CONTROLLER_INIT_CONFIG_DEFAULT();

	do
	{
		if (esp_bt_controller_init(&stBtDefaultConfig) != ESP_OK)
		{
			break;
		}

		if (esp_bt_controller_enable(ESP_BT_MODE_BLE) != ESP_OK)
		{
			break;
		}
		bRetVal = true;
	} while (0);

	return bRetVal;
}
/*-----------------------------------------------------------------------------
Purpose : Bluetooth Stack init and enable
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleStackInitAndEnable()
{
	bool bRetVal = false;

	do
	{
		if (esp_bluedroid_init() != ESP_OK)
		{
			break;
		}

		if (esp_bluedroid_enable() != ESP_OK)
		{
			break;
		}
		bRetVal = true;
	} while (0);

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Set Mtu length
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleSetMtu()
{
	bool bRetVal = false;

	if (esp_ble_gatt_set_local_mtu(512) == ESP_OK)
	{
		printf("MTU set to 512 bytes\n\r");
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Register gap callback
Inputs  : Callback
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleRegisterGapCallback(BleGapCb Callback)
{
	bool bRetVal = false;

	if (esp_ble_gap_register_callback(Callback) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Register gatt callback
Inputs  : Callback
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleRegisterGattCallback(BleGattCb Callback)
{
	bool bRetVal = false;

	if (esp_ble_gatts_register_callback(Callback) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Register gatt Application
Inputs  : ucId - Application Id	
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleGattAppRegister(unsigned char ucId)
{
	bool bRetVal = false;

	if (esp_ble_gatts_app_register(ucId) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Start advertising
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleGapStartAdvertising()
{
	bool bRetVal = false;

	if (esp_ble_gap_start_advertising(&stBleAdvParams) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : stop advertising
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleGapStopAdvertising()
{
	bool bRetVal = false;

	if (esp_ble_gap_stop_advertising() == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Set device name
Inputs  : pucAdvName - Advertising name
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleSetDeviceName(unsigned char *pucAdvName)
{
	bool bRetVal = false;

	if (NULL != pucAdvName)
	{
		if (esp_ble_gap_set_device_name((char*)pucAdvName) == ESP_OK)
		{
			bRetVal = true;
		}
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : This function is called to override the BTA default ADV parameters.
Inputs  : None
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleConfigAdvData()
{
	bool bRetVal = false;

	if (esp_ble_gap_config_adv_data(&stAdvData) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Create a service. When service creation is done, a callback event ESP_GATTS_CREATE_EVT is called to report status and service ID to the profile. The service ID obtained in the callback function needs to be used when adding included service and characteristics/descriptors into the service.
Inputs  : GattsIf - Gatt interface id
Inputs  : pstService_id - Service uuid
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleCreateService(esp_gatt_if_t GattsIf, esp_gatt_srvc_id_t *pstService_id)
{
	bool bRetVal = false;

	if (NULL != pstService_id)
	{
		if (esp_ble_gatts_create_service(GattsIf, pstService_id, GATTS_NUM_HANDLE_TEST_A) == ESP_OK)
		{
			bRetVal = true;
		}
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Start service
Inputs  : usServiceHandle - Service handle
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleStartService(unsigned short usServiceHandle)
{
	bool bRetVal = false;

	if (esp_ble_gatts_start_service(usServiceHandle) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Add characteristics
Inputs  : usServiceHandle - Service handle
Inputs  : pstCharuuid - Characteristic uuid
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleAddChar(unsigned short usServiceHandle,  esp_bt_uuid_t  *pstCharuuid, uint8_t ucProperty)
{
	bool bRetVal = false;

	if (NULL != pstCharuuid)
	{
		if (esp_ble_gatts_add_char(usServiceHandle, pstCharuuid,ESP_GATT_PERM_READ | 
						ESP_GATT_PERM_WRITE, ucProperty, &stAttributeValue, NULL) == ESP_OK)
		{
			bRetVal = true;
		}
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Add characteristic descriptor
Inputs  : usServiceHandle - Service handle
Inputs  : pstCharuuid - Characteristic uuid
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleAddCharDescriptor(unsigned short usServiceHandle, esp_bt_uuid_t* pstDescruuid)
{
	bool bRetVal = false;

	if (NULL != pstDescruuid)
	{
		stPropertyA = ESP_GATT_CHAR_PROP_BIT_READ | ESP_GATT_CHAR_PROP_BIT_WRITE 
												| ESP_GATT_CHAR_PROP_BIT_NOTIFY;

		if (esp_ble_gatts_add_char_descr(usServiceHandle, pstDescruuid, ESP_GATT_PERM_READ | 
													ESP_GATT_PERM_WRITE, NULL, NULL) == ESP_OK)
		{
			bRetVal = true;
		}
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Send response
Inputs  : GattsIf - Gatt interface id
Inputs  : usConnId - Connection id
Inputs  : ulTransId - Transcation id
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleGattSendResponse(esp_gatt_if_t GattsIf, unsigned short usConnId, unsigned long ulTransId)
{
	bool bRetVal = false;
	esp_gatt_status_t status2 = ESP_GATT_OK;

	if (esp_ble_gatts_send_response(GattsIf, usConnId, ulTransId, status2, NULL) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Close the gatt connection
Inputs  : GattsIf - Gatt interface id
Inputs  : usConnId - Connection id
Outputs : None
Returns : true for Success else false
Notes   : None
-----------------------------------------------------------------------------*/
bool BleGattClose(esp_gatt_if_t GattsIf, unsigned short usConnId)
{
	bool bRetVal = false;

	if (esp_ble_gatts_close(GattsIf, usConnId) == ESP_OK)
	{
		bRetVal = true;
	}

	return bRetVal;
}

/*-----------------------------------------------------------------------------
Purpose : Ble Initialization
Inputs  : None
Inputs  : None
Outputs : None
Returns : BLE_ERROR
Notes   : None
-----------------------------------------------------------------------------*/
BLE_ERROR EnableAndConfigureBle()
{
	BLE_ERROR eReturn = 0;

	do
	{
		if (!BleControllerInitAndEnable())
		{
			printf("Controller init failed \r\n");
			eReturn = BLE_CONTROLLER_INIT_FAIL;
			break;
		}

		if(!BleStackInitAndEnable())
		{
			printf("Stack init failed \r\n");
			eReturn = BLE_STACK_INIT_FAIL;
			break;
		}

		eReturn = BLE_OK;
	} while (0);

	return eReturn;
}
//EOF