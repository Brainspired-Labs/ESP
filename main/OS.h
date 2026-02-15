
/**
 * @file    : OS.h
 * @brief   : OS Handler source file
 * @author  : Govind Mahesh
 * @date    : 17-12-2024
 */

/****************************************************INCLUDES****************************************************** */
#include <stdbool.h>
#include <stdint.h>

// #define MONITOR_HEAP
/****************************************************TYPEDEFS****************************************************** */
typedef void (*TaskFunction) (void *pvArgs);
typedef void (*SwTimerCb)(const char *arg);
/************************************************FUNCTION DEFINITION*********************************************** */

bool OsTaskCreate(TaskFunction Task, const char *name, uint32_t ulStackSize,
                                void* pvArgs, uint32_t ulPriority, void** pTaskHandle);
void OsTaskDelete(void*  pTaskHandle);
void OsTaskSuspend(void* pTaskHandle);
void OsTaskResume(void* pTaskHandle);
bool OsSemaphoreCreate(void**  pSemHandle);
bool OsSemaphoreGive(void*  pSemHandle);
bool OsSemaphoreTake(void*  pSemHandle);
bool OsSemaphoreIsAvailable(void * pSemHandle);
void OsDelay(int nDelay);
void OsTaskYield();
bool OsTaskCreateOnCPUcore(TaskFunction Task, const char *name, uint32_t ulStackSize,
                                void* pvArgs, uint32_t ulPriority, void  ** pTaskHandle, uint8_t ucCPUcore);
bool CreateCircularBuffer(void **pCircQHandle, uint32_t ulLength);
bool PushToCircuilarQ(void *pCircQHandle,  uint8_t*pucData, uint32_t ulLength);
bool PushToCircuilarQFromISR(void *pCircQHandle,  uint8_t*pucData, uint32_t ulLength);
bool PopFromCircuilarQ(void *pCircQhandle, uint32_t* pulLength, void *pvData);
bool PopFromCircuilarQInISR(void *pCircQhandle, uint32_t* pulLength, void *pvData);
bool OsEventCreate(void **pEventHandle);
bool OsEventSetBit(void *pEventHandle, const uint32_t ulBitsToSet);
void OsDeleteEvent(void *pEventHandle);
bool WaitForOsEvents(void *pEventHandle, const uint32_t ulWaitBits);
bool OsClearEventBits(void *pEventHandle, const uint32_t ulBitsToClr);
bool OsQueueCreate(uint8_t ucNoOfBuff, uint16_t usSizeofBuffer, void **psQueueHdl);
bool PushToQueue(void *psQueueHdl, uint8_t *pucBuffer);
bool PopFromQueue(void *psQueueHdl, uint8_t *pucBuffer);
bool CreateSwTimer(void **pvTimerHandler, char *pcTimer, SwTimerCb TimerCb,uint64_t ullTimeout, bool bOneShot);
bool StartSwTimer(uint64_t ullTimeout, void *pvSwTimerHandler);
bool IsSwTimerActive(void *pvSwTimerHandler);
bool SwTimerRestart(void *pvSwTimerHandler);
bool SwTimerStop(void *pvSwTimerHandler);
void *GetTaskHandle(const char *pcTaskName);
void DeleteTask(const char *pcTaskname);
void ResumeTask(const char* pcTaskName);
void vPrintCurrentTaskDetails(void);
void SuspendTaskUsingTaskName(const char* pcTaskName);
void EnterCriticalSection();
void ExitCriticalSection();
void OsQueueDelete(void** pvQHandle);
bool OsCreateStaticQueue(uint8_t ucNoOfBuff, uint16_t usSizeofBuffer, uint8_t *pcBuffer, void **psQueueHdl);