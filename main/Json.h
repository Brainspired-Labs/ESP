/**
 * @file Packethandler.h
 * @brief file containg functions for handling packets
 * @author Govind Mahesh
 * @date  18-12-2024
 * @note
*/

#ifndef _JSON_HANDLER_H
#define _JSON_HANDLER_H

/**************************************INCLUDES***************************/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
/**************************************MACROS*****************************/

/**************************************TYPEDEFS***************************/
typedef enum __eJsonDataType
{
    NUMBER,
    STRING,
    ARRAY,
    OBJECT,
    BOOL,
}_eJsonDataType;

/***********************************FUNCTION DECLARATION******************/

bool AddItemtoJsonObject(void *pcJsonHandle, _eJsonDataType JsondataType, const char *pcKey, 
                    void *pcValue, uint8_t ucLen);

bool ParseRcvdData(char *pData, const char *pckey, _eJsonDataType JsondataType, uint16_t ucLen, void *pvData);
bool FreeJson(void *psJsonHandle);
bool AddArrayToJsonObject(void *pcJsonHandle, _eJsonDataType JsondataType, const char *pcKey,
                    void *pcValue, uint8_t ucRowSize,uint8_t ucColumnSize);
bool CreateJSON(void **pcJsonHandle);
char *GetJson(void *psJsonHandle);
bool FreeJsonBuffer(char **pcData);
#endif