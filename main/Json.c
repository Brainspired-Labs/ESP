/**
 * @file Packethandler.h
 * @brief file containg functions for handling packets
 * @author Govind Mahesh
 * @date  18-12-2024
 * @note
*/
 
 
/**************************************INCLUDES***************************/
#include "json.h"
#include <stdio.h>
#include "cJSON.h"
//#include "esp_mac.h"
/**************************************MACROS*****************************/
typedef cJSON JSON;
/**************************************TYPEDEFS***************************/
 
static cJSON *pRoot = NULL;
/***********************************FUNCTION DEFINITION*******************/
 
/**
 * @brief function to add json object to json
 * @param psJsonHandle - Json object handle
 * @param pcKey - Key name
 * @param pcValue - value
 * @param ucLen - value length
 * @return true or false
*/
bool AddItemtoJsonObject(void *psJsonHandle, _eJsonDataType JsondataType, const char *pcKey,
                    void *pcValue, uint8_t ucLen)
{
    uint8_t ucIndex = 0;
    bool bRetVal = false;
 
    if (psJsonHandle && pcKey && pcValue)
    {
        switch(JsondataType)
        {
            case NUMBER:
                         cJSON_AddNumberToObject((struct cJSON * const)psJsonHandle, pcKey, *((int*)(pcValue)));
                         break;
            case STRING: cJSON_AddStringToObject((struct cJSON * const)psJsonHandle, pcKey, (char* )pcValue);
                         break;
            case OBJECT:    
                         break;
            case ARRAY:  
                    {
                        cJSON *pcData = NULL;
                        pcData = cJSON_AddArrayToObject((struct cJSON * const)psJsonHandle, pcKey);
 
                        if (pcData)
                        {
                            for (ucIndex = 0; ucIndex < ucLen; ucIndex++)
                            {
                                cJSON_AddItemToArray(pcData, cJSON_CreateString((const char*)pcValue+ucIndex));
                            }
                        }
                    }
                         break;
            default:
                    break;                          
        }
        bRetVal = true;
    }
 
    return bRetVal;
}

/**
 * @brief       : Create a JSON
 * @param[out]  : psJsonHandle - JSON handle
 * @return      : true for success
 */
bool CreateJSON(void **psJsonHandle)
{
    bool bRetVal = false;
    cJSON *pRoot = NULL;

    if (psJsonHandle)
    {
        pRoot = cJSON_CreateObject();
        *psJsonHandle = (void *)pRoot;
        if (*psJsonHandle)
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}

/**
 * @brief       : Adding array to JSON
 * @param[in]   : JsondataType - JSON array type 
 * @param[in]   : pcKey - Json Key
 * @param[in]   : pcValue - Array to be added
 * @param[in]   : ucLen - Length of Array
 * @param[out]  : psJsonHandle - Json handle
 */
bool AddArrayToJsonObject(void *psJsonHandle, _eJsonDataType JsondataType, const char *pcKey,
                    void *pcValue, uint8_t ucRowSize,uint8_t ucColumnSize)
{
    uint32_t ulIndex = 0;
    uint8_t ucIdx = 0;
    bool bRetVal = false;

    cJSON *pcData = NULL;
    pcData = cJSON_AddArrayToObject((cJSON*)psJsonHandle, pcKey);

    switch(JsondataType)
    {
        case NUMBER:    
                        printf("No operations\n\r");
                        bRetVal = true;
                        break;
        case STRING:
                        if (pcData)
                        {
                            for (ucIdx = 0; ucIdx < ucRowSize; ucIdx++)
                            {
                                if (*((char *)pcValue+ulIndex))
                                {
                                    cJSON_AddItemToArray(pcData, cJSON_CreateString((char*)pcValue+ulIndex));
                                    ulIndex+=ucColumnSize;
                                }
                            }
                            bRetVal = true;
                        }
                        break;    
        default:
                        break;            
    }

    return bRetVal;
}

/**
 * @brief       : Free JSON object
 * @param[in]   : pcJsonhandle - Json Object
 * @return      : true for success
 */
bool FreeJson(void *psJsonHandle)
{
    bool bRetVal = false;

    if (psJsonHandle)
    {
        cJSON_Delete((cJSON*)psJsonHandle);
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       :  Get JSON string
 * @param[in]   :  psJsonHandle - JSON handle
 * @return      :  JSON string
 */
char *GetJson(void *psJsonHandle)
{
    return cJSON_Print((cJSON*)psJsonHandle);
}

/**
 * @brief       : Free JSON string memory
 * @param[in]   : pcData - JSON string 
 * @return      : true for success
 */
bool FreeJsonBuffer(char **pcData)
{
    bool bRetVal = false;

    if (pcData)
    {
        cJSON_free(*pcData);
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief Parse received data
 * @param pData - received data
 * @param pckey - key
 * @param JsondataType - Json Object data type
 * @param ucLen - length of received data
 * @param pvData - Buffer to store
 * @return true or false
*/
bool ParseRcvdData(char *pData, const char *pckey, _eJsonDataType JsondataType, uint16_t ucLen, void *pvData)
{
    bool bRetVal = false;
    cJSON *RxData = NULL;
    cJSON *arrayItem = NULL;
    cJSON *root = NULL;
    char *pcBuf = NULL;
    int arraySize;
    const char *json_str = "{\"C\": \"Mit5.5\", \"age\": 30, \"city\": \"Wonderland\"}";
    do
    {
        if (!(pData && pckey && ucLen))
        {
            printf("ERROR: Invalid parameters for ParseRcvdData\n");
            break;
        }
    
        switch (JsondataType)
        {
        case NUMBER:
                printf("\nin ParseRcvdData number");
                root = cJSON_Parse(pData);
                RxData = cJSON_GetObjectItem(root, pckey);
                if (RxData)
                {
                     if (RxData->valuestring)
                    {
                    *(uint32_t *)pvData = (RxData->valuedouble);
                  //  *(uint32_t *)pvData = (RxData->valuestring);
                    bRetVal = true;
                    }
                }

            break;
        case STRING:

         //printf("\nin ParseRcvdData string");
                //memset((char *)pvData, 0, ucLen); //was inflating when len>64
                memset((char *)pvData, 0, 30); //custom length as single value will not exceed 30.
                root = cJSON_Parse(pData);
                RxData = cJSON_GetObjectItem(root, pckey);
                if (RxData)
                {
           //         printf("\n  RxData\n");
                    if (RxData->valuestring)
                    {
             //           printf("\n IF RxData\n");
                        strcpy((char *)pvData, RxData->valuestring);
               //           printf("\npost strcpy %s\n",RxData->valuestring);
                        bRetVal = true;
                    }
                }  // OLD
                    
           
            break;
        case OBJECT:

                root = cJSON_Parse(pData);
                RxData = cJSON_GetObjectItem(root, pckey);
                if (RxData)
                {

                    pcBuf = cJSON_Print(RxData);
                    strcpy((char *)pvData, (char *)pcBuf);
                    free(pcBuf);
                    bRetVal = true;
                }
                else
                {
                    bRetVal = false;
                    printf("ERROR: Object not found\n");
                }

            break;

        case ARRAY:
            
            root = cJSON_Parse(pData);
            
            RxData = cJSON_GetObjectItem(root, pckey);
            if(RxData != NULL)
            {
                if (RxData && cJSON_IsArray(RxData))
                {
                    arraySize = cJSON_GetArraySize(RxData);

                    for (int i = 0; i < arraySize; i++)
                    {
                        arrayItem = cJSON_GetArrayItem(RxData, i);

                        if (arrayItem != NULL)
                        {
                            memcpy(pvData, arrayItem->valuestring, strlen(arrayItem->valuestring));
                            pvData = pvData + ucLen;
                            bRetVal = true;
                        }
                    }
                }
            }
            break;

            case BOOL:
            {
                cJSON *root = cJSON_Parse(pData);
                RxData = cJSON_GetObjectItemCaseSensitive(root, pckey);
    
                if (RxData)
                {
                    if (cJSON_IsBool(RxData) == 1)
                    {
                        if (cJSON_IsTrue(RxData) == 1)
                        {
                            *(bool *)pvData = true;
                        }
                        else
                        {
                            *(bool *)pvData = false;
                        }
                    }              
                }
                else
                {
    
                }
            }
            break;
    
        default:
            break;
        }

        cJSON_Delete(root);
    } while (0);
 
    return bRetVal;
}