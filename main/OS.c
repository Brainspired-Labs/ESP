
/**
 * @file    : OS.c
 * @brief   : OS Handler source file
 * @author  : Govind Mahesh
 * @date    : 17-12-2024
 */

/******************************************************INCLUDES*******************************************************/
#include "OS.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#ifdef RING
#include "freertos/ringbuf.h"
#endif // Ring
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "esp_mac.h"

/******************************************************MACROS*********************************************************/
/******************************************************TYPEDEFS*******************************************************/
typedef TaskHandle_t TaskHandle;
typedef TaskFunction_t TaskHandler;
typedef SemaphoreHandle_t SemaphoreHandle;
typedef EventGroupHandle_t EventGroupHandle;
typedef QueueHandle_t QueueHandle;

static SwTimerCb fpSwTimerCb = NULL;
static StaticQueue_t xStaticQueue;

/***************************************************FUNC DEFINITION***************************************************/
/**
 * @brief Creates a new task in the FreeRTOS system.
 * @param Task The task function to execute.
 * @param name The name of the task.
 * @param ulStackSize The size of the stack allocated for the task.
 * @param ulPriority The priority of the task.
 * @param  pTaskHandle Pointer to the task handle.
 * @return true if the task was created successfully, false otherwise.
 */
bool OsTaskCreate(TaskFunction Task, const char *name, uint32_t ulStackSize,
                                void* pvArgs, uint32_t ulPriority, void  ** pTaskHandle) 
{
    bool bRetVal = false;
    TaskHandle_t TaskHdl = NULL;

    if ( pTaskHandle == NULL) 
    {
        return bRetVal;
    }
    //xTaskCreate(uart_read_task, "uart_read_task", 4096, NULL, configMAX_PRIORITIES - 1, NULL) // put by mitesh for reference
    if (pdPASS == xTaskCreate(Task, name, ulStackSize, pvArgs, ulPriority, &TaskHdl))  
    {
        *(TaskHandle *) pTaskHandle = TaskHdl;
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       Creates a FreeRTOS task pinned to a specific CPU core.
 * @param[in]   Task : The function to be executed as the task.
 * @param[in]   name : The name of the task.
 * @param[in]   ulStackSize : The size of the task's stack.
 * @param[in]   pvArgs : Arguments to pass to the task function.
 * @param[in]   ulPriority : The priority of the task.
 * @param[out]  pTaskHandle : Pointer to a variable that will store the task handle.
 * @param[in]   ucCPUcore : The CPU core to which the task will be pinned.
 * @return      bool : Returns true if the task is successfully created, false otherwise.
 */
bool OsTaskCreateOnCPUcore(TaskFunction Task, const char *name, uint32_t ulStackSize,
                                void* pvArgs, uint32_t ulPriority, void  ** pTaskHandle, uint8_t ucCPUcore)
{
    bool bRetVal = false;
    TaskHandle TaskHdl = NULL;

    if ( pTaskHandle == NULL) 
    {
        return bRetVal;
    }

    if (pdPASS == xTaskCreatePinnedToCore(Task, name, ulStackSize, pvArgs, ulPriority, &TaskHdl, ucCPUcore))  
    {
        *(TaskHandle *) pTaskHandle = TaskHdl;
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       Retrieves the handle of the currently running task.
 * @param[in]   pcTaskName : The name of the task (currently unused in this implementation).
 * @return      void* : The handle of the currently running task.
 */
void * GetTaskHandle(const char *pcTaskName)
{
    TaskHandle_t pTaskhandle = NULL;
    pTaskhandle =  xTaskGetCurrentTaskHandle();
    return pTaskhandle;
}

/**
 * @brief       Forces the current task to yield, allowing other tasks of equal or higher priority to run.
 * @param[in]   : None
 * @param[out]  : None
 * @return      : None
 */
void OsTaskYield()
{
    taskYIELD();
}

/**
 * @brief       Deletes a FreeRTOS task by its name.
 * @param[in]   pcTaskname : The name of the task to be deleted.
 * @param[out]  : None
 * @return      : None
 */
void DeleteTask(const char *pcTaskname)
{
    TaskHandle pTaskhdl;
    if (pcTaskname)
    {
       pTaskhdl = xTaskGetHandle(pcTaskname);

       if (pTaskhdl)
       {
            printf("Deleted %s\n\r", pcTaskname);
            vTaskDelete(pTaskhdl);
            vTaskDelay(pdMS_TO_TICKS(10));
#ifdef MONITOR_HEAP
    printf("\x1B[34m Free heap size (after delete): %d bytes\x1B[0m\n\r", esp_get_free_heap_size());
#endif
            
       }
    }
}

/**
 * @brief Deletes a specified task in the FreeRTOS system.
 * 
 * @param xHandle Pointer to the task handle of the task to be deleted.
 */

void OsTaskDelete(void* pTaskHandle)
{
    if((TaskHandle *)pTaskHandle)
    {
        vTaskDelete(*(TaskHandle *) pTaskHandle);
    }
    else
    {
        printf("Deleting Task\n\r");
        vTaskDelete(NULL);
    }
}

/**
 * @brief       : Suspend a task using freeRTOS task name
 * @param[in]   : pcTaskName - Name of the task
 * @return      : None
 */
void SuspendTaskUsingTaskName(const char* pcTaskName)
{
    TaskHandle pTaskhdl;

    if (pcTaskName)
    {
       pTaskhdl = xTaskGetHandle(pcTaskName);

       if (pTaskhdl)
       {
            printf("Supending task:  %s\n\r", pcTaskName);
            vTaskSuspend(pTaskhdl); 
       }
    }
}

/**
 * @brief Suspends a specified task in the FreeRTOS system.
 * 
 * @param xHandle Pointer to the task handle of the task to be suspended.
 */

void OsTaskSuspend(void  * pTaskHandle)
{
    if((TaskHandle *) pTaskHandle != NULL)
    {
        vTaskSuspend(*(TaskHandle *) pTaskHandle);
    }
    else
    {
        vTaskSuspend(NULL);
    }
}

/**
 * @brief Resumes a specified task in the FreeRTOS system.
 * @param xHandle Pointer to the task handle of the task to be resumed.
 */

void OsTaskResume(void * pTaskHandle)
{
    if((TaskHandle *) pTaskHandle != NULL)
    {
        vTaskResume(*(TaskHandle *) pTaskHandle);
    }
}

/**
 * @brief       Resumes a paused FreeRTOS task by its name.
 * @param[in]   pcTaskName : The name of the task to be resumed.
 * @param[out]  : None
 * @return      : None
 */
void ResumeTask(const char* pcTaskName)
{
    TaskHandle pTaskhdl;
    if (pcTaskName)
    {
       pTaskhdl = xTaskGetHandle(pcTaskName);

       if (pTaskhdl)
       {
            printf("Resuming %s\n\r", pcTaskName);
            vTaskResume(pTaskhdl);
            vTaskDelay(pdMS_TO_TICKS(100));
#ifdef MONITOR_HEAP
    printf("\x1B[34m Free heap size (after resume): %d bytes\x1B[0m\n\r", esp_get_free_heap_size());
#endif
            
       }
       else
       {
            printf("E: Empty task handle");
       }
    }
}

/**
 * @brief Creates a binary semaphore in the FreeRTOS system.
 * 
 * @param  pSemHandle Pointer to the semaphore handle to be created.
 * 
 * @return true if the semaphore was created successfully, false otherwise.
 */

bool OsSemaphoreCreate(void**  pSemHandle)
{
    bool bRetVal = false;
    
    *(SemaphoreHandle *) pSemHandle = xSemaphoreCreateBinary();

    if (*(SemaphoreHandle *) pSemHandle) 
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief Gives (releases) a binary semaphore in the FreeRTOS system.
 * 
 * @param  pSemHandle Pointer to the semaphore handle to be given.
 */

bool OsSemaphoreGive(void*  pSemHandle)
{
    bool bRetVal = false;

    if ( pSemHandle)
    {
        if (pdTRUE == xSemaphoreGive(*(SemaphoreHandle *) pSemHandle))
        {
            bRetVal = true;
        }
    }

    return bRetVal; 
}

/**
 * @brief Takes (acquires) a binary semaphore in the FreeRTOS system.
 * 
 * @param  pSemHandle Pointer to the semaphore handle to be taken.
 */

bool OsSemaphoreTake(void*  pSemHandle)
{
    bool bRetVal = false;

    if ( pSemHandle)
    {
        if (pdTRUE == xSemaphoreTake(*(SemaphoreHandle *) pSemHandle, ( TickType_t ) 10))
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}

/**
 * @brief Checks if a binary semaphore is available in the FreeRTOS system.
 * 
 * @param  pSemHandle Pointer to the semaphore handle to be checked.
 * 
 * @return true if the semaphore is available, false otherwise.
 */

bool OsSemaphoreIsAvailable(void * pSemHandle)
{
    bool bRetVal = false;
    uint32_t ulSemCount = 0;
    if (*(SemaphoreHandle *)pSemHandle != NULL)
    {
        ulSemCount = uxSemaphoreGetCount(*(SemaphoreHandle *) pSemHandle);
        if (ulSemCount != 0)
        {
            bRetVal = true;
        } 
    }

    return bRetVal;
}
#ifdef RING
/**
 * @brief Create a circuilar Q
 * @param[in] :  ulLength - Length of Q
 * @param[out]: pCircQHandle - CircQHandle
 * @return : true for success 
 */
bool CreateCircularBuffer(void **pCircQHandle,  uint32_t  ulLength)
{
    bool bRetVal = false;
    RingbufHandle_t CircQ; 

    if (pCircQHandle)
    {
        printf("Q handle OK \n\r");
       CircQ = xRingbufferCreate( ulLength, RINGBUF_TYPE_BYTEBUF);
       *(RingbufHandle_t *)pCircQHandle = (void *)CircQ;
       if (*((RingbufHandle_t *)*pCircQHandle))
       {
            printf("Q created \n\r");
            bRetVal = true;
       }
       else
       {
            printf("E: Q created \n\r");
       }
    }

    return bRetVal;
}

/**
 * @brief Send Data to Circuilar Q
 * @param[in] : pucData - Data to send
 * @param[in] :  ulLength - length of data
 * @param[in]: pCircQHandle - CircQHandle
 * @return : true for success 
 */
bool PushToCircuilarQ(void *pCircQHandle,  uint8_t*pucData,  uint32_t  ulLength)
{
    bool bRetVal = false;

    if (pCircQHandle)
    {
        printf("buffer size: %d\n\rlength data:%d\n\r", xRingbufferGetCurFreeSize((RingbufHandle_t *)pCircQHandle), ulLength);   
        if (pdTRUE == xRingbufferSend((RingbufHandle_t *)pCircQHandle, pucData,  ulLength, pdMS_TO_TICKS(10)))
        {
            bRetVal = true;
        }
        else
        {
            printf("E: Data not pushed to Circ Q\n\r");
        }
    }
    else
    {
        printf("E: Circ Q not created\n\r");
    }

    return bRetVal;
}

/**
 * @brief Send Data to Circuilar Q from ISR
 * @param[in] : pucData - Data to send
 * @param[in] :  ulLength - length of data
 * @param[in]: pCircQHandle - CircQHandle
 * @return : true for success 
 */
bool PushToCircuilarQFromISR(void *pCircQHandle,  uint8_t*pucData,  uint32_t  ulLength)
{
    bool bRetVal = false;

    if (pCircQHandle)
    {
        if (pdTRUE == xRingbufferSendFromISR(*(RingbufHandle_t *)pCircQHandle, pucData,  ulLength, pdFALSE))
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}

/**
 * @brief Receive Data From Circuilar Q
 * @param[out] : pvData - Data to receive
 * @param[in]  : p ulLength - length of data
 * @param[in]  : pCircQHandle - CircQHandle
 * @return     : true for success 
 */
bool PopFromCircuilarQ(void *pCircQhandle,  uint32_t* pulLength, void *pvData)
{
    bool bRetVal= false;
    void *pData = NULL;

    if (pCircQhandle)
    {
        pData = xRingbufferReceive((RingbufHandle_t *)pCircQhandle, pulLength, pdMS_TO_TICKS(100));

        if (pData != NULL)
        {
            memcpy(pvData, pData, *pulLength);
            vRingbufferReturnItem((RingbufHandle_t *)pCircQhandle, pData);
            bRetVal = true;
        }
    }

    return bRetVal;
}

/**
 * @brief      : Receive Data From Circuilar Q in ISR
 * @param[out] : pvData - Data to receive
 * @param[in]  : pulLength - length of data
 * @param[in]  : pCircQHandle - CircQHandle
 * @return     : true for success 
 */
bool PopFromCircuilarQInISR(void *pCircQhandle,  uint32_t* pulLength, void *pvData)
{
    bool bRetVal= false;

    if (pCircQhandle)
    {
        pvData = xRingbufferReceiveFromISR(*(RingbufHandle_t *)pCircQhandle, pulLength);

        if (pvData != NULL)
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}
#endif //Ring
/**
 * @brief     : Delay function for OS
 * @param[in] : nDelay - Delay in ms
 * @return    : None
 */
void OsDelay(int nDelay)
{
    vTaskDelay(pdMS_TO_TICKS(nDelay));
}

/**
 * @brief       : Create events
 * @param[out]  : pEventHandle - Event handle
 * @return      : true for success   
 */
bool OsEventCreate(void **pEventHandle)
{
    bool bRetVal = false;  

    *(EventGroupHandle*)pEventHandle = xEventGroupCreate();
    
    if (*(EventGroupHandle*)pEventHandle) 
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       : Setting OS events
 * @param[in]   : pEventHandle - Event handle
 * @param[in]   : ulBitsToSet - Bits to set
 * @return      : true for success
 */
bool OsEventSetBit(void *pEventHandle, const uint32_t ulBitsToSet)
{
    EventBits_t xResult;
    bool bRetVal = false;  
    xResult = xEventGroupSetBits((EventGroupHandle_t)pEventHandle, ulBitsToSet);

    if ((xResult & ulBitsToSet) == ulBitsToSet)
    {
         bRetVal = true;
    } 
    return bRetVal;
}

/**
 * @brief       : Delete Os Events
 * @param[in]   : pEventHandle - Event handle
 * @return      : None
 */
void OsDeleteEvent(void *pEventHandle)
{
    if( pEventHandle != NULL )
    {
        vEventGroupDelete((EventGroupHandle_t)pEventHandle);
    }
}

/**
 * @brief       : Wait for OS events
 * @param[in]   : pEventHandle - Event handle
 * @param[in]   : ulWaitBits - Bits to wait
 * @return      : true for success
 */
bool WaitForOsEvents(void *pEventHandle, const uint32_t ulWaitBits)
{
    bool bRetVal = false;

    if (pEventHandle)
    {
        EventBits_t uxBits = xEventGroupWaitBits(
                            (EventGroupHandle_t) pEventHandle,
                            ulWaitBits,
                            pdFALSE,      // Clear the bits after returning
                            pdFALSE,     // Wait for any bit (not all)
                            0);
        if (ulWaitBits == (uxBits & ulWaitBits))
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}

/**
 * @brief       : Clear OS events
 * @param[in]   : pEventHandle - Event handle
 * @param[in]   : ulBitsToClr - Bits to clear
 * @return      : true for success
 */
bool OsClearEventBits(void *pEventHandle, const uint32_t ulBitsToClr)
{
    EventBits_t xResult;
    bool bRetVal = false;  
    xResult = xEventGroupClearBits((EventGroupHandle_t)pEventHandle, ulBitsToClr);

    if ((xResult & ulBitsToClr) == 0)
    {
         bRetVal = true;
    } 
    return bRetVal;
}

/**
 * @brief       Creates a static FreeRTOS queue with the given number of buffers and buffer size.
 * @param[in]   ucNoOfBuff : The number of buffers in the queue.
 * @param[in]   usSizeofBuffer : The size of each buffer in the queue.
 * @param[in]   pcBuffer : Pointer to the memory area that will hold the queue's buffers.
 * @param[out]  psQueueHdl : Pointer to store the queue handle.
 * @return      : bool : Returns true if the queue is successfully created, false otherwise.
 */
bool OsCreateStaticQueue(uint8_t ucNoOfBuff, uint16_t usSizeofBuffer, uint8_t *pcBuffer, void **psQueueHdl)
{
    bool bRetVal = false;
    QueueHandle NewQue;

    NewQue = xQueueCreateStatic(ucNoOfBuff, usSizeofBuffer, pcBuffer, &xStaticQueue);
    *(QueueHandle*)psQueueHdl = NewQue;

    if (!*psQueueHdl) 
    {
        printf("Queue is not created\n\r");
    }
    else
    {
        bRetVal = true;
    }

    return bRetVal;   
}

/**
 * @brief       Creates a dynamic FreeRTOS queue with the given number of buffers and buffer size.
 * @param[in]   ucNoOfBuff : The number of buffers in the queue.
 * @param[in]   usSizeofBuffer : The size of each buffer in the queue.
 * @param[out]  psQueueHdl : Pointer to store the queue handle.
 * @return      : bool : Returns true if the queue is successfully created, false otherwise.
 */
bool OsQueueCreate(uint8_t ucNoOfBuff, uint16_t usSizeofBuffer, void **psQueueHdl)
{
    bool bRetVal = false;
    QueueHandle NewQue;

    NewQue = xQueueCreate(ucNoOfBuff, usSizeofBuffer);
    *(QueueHandle*)psQueueHdl = NewQue;

    if (!*psQueueHdl) 
    {
        printf("Queue is not created\n\r");
    }
    else
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       Pushes data to a FreeRTOS queue if space is available.
 * @param[in]   psQueueHdl : Handle to the queue to which data should be pushed.
 * @param[in]   pucBuffer : Pointer to the data buffer to be sent to the queue.
 * @return      : bool : Returns true if the data is successfully pushed to the queue, false otherwise.
 */
bool PushToQueue(void *psQueueHdl, uint8_t *pucBuffer)
{
    bool bRetVal=false;

    if (uxQueueSpacesAvailable((QueueHandle_t)psQueueHdl)!= 0)
    {
        if( xQueueSend( (QueueHandle_t)psQueueHdl, pucBuffer, (TickType_t)0) != pdPASS )
        {
            printf("Sending data to Q failed\n\r");
        }
        else
        {
            bRetVal = true;
        }
    }
    else
    {
        PopFromQueue(psQueueHdl, pucBuffer);
    }

    return bRetVal;
}

/**
 * @brief       Pops data from a FreeRTOS queue.
 * @param[in]   psQueueHdl : Handle to the queue from which data should be popped.
 * @param[out]  pucBuffer  : Pointer to the buffer where the received data will be stored.
 * @return      : bool : Returns true if data was successfully popped from the queue, false otherwise.
 */
bool PopFromQueue(void *psQueueHdl, uint8_t *pucBuffer)
{
    bool bRetVal=false;

    if( xQueueReceive( (QueueHandle_t)psQueueHdl, pucBuffer, (TickType_t)0) != pdPASS )
    {
        // printf("Q empty\n\r");
    }
    else
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       Deletes a FreeRTOS queue and frees its resources.
 * @param[in]   pvQHandle : Pointer to the queue handle to be deleted.
 * @return      : None
 */
void OsQueueDelete(void** pvQHandle)
{
    vQueueDelete((QueueHandle_t)*pvQHandle);
}

/**
 * @brief       Timer callback function that is called when the timer expires.
 * @param[in]   xTimer : Handle to the timer that triggered the callback.
 * @return      : None
 */
void TimerCallbackFunction( TimerHandle_t xTimer )
{
    fpSwTimerCb(pcTimerGetName(xTimer));
}

/**
 * @brief        : Create a FreeRTOS software timer
 * @param[out]   : pvTimerHandler - Timer handle
 * @param[in]    : pcTimer - Timer ID
 * @param[in]    : TimerCb - Timer Callback
 * @param[in]    : ullTimeout - Timeout
 * @return       : true for success
 */
bool CreateSwTimer(void **pvTimerHandler, char *pcTimer, SwTimerCb TimerCb,uint64_t ullTimeout, bool bOneShot)
{  
   
    *(TimerHandle_t *)pvTimerHandler = xTimerCreate(
        pcTimer, /*name*/
        pdMS_TO_TICKS(ullTimeout), /*period/time*/
        bOneShot,/*One Shot*/
        NULL,/*timer id*/
        TimerCallbackFunction);/*callback*/
 
    if(*pvTimerHandler == NULL || TimerCb == NULL)
    {
        return false;
    }
 
    fpSwTimerCb = TimerCb;
 
    return true;
 
}

/**
 * @brief       : Start software timer
 * @param[in]   : ullTimeout - Timeout
 * @param[in]   : pvSwTimerHandler - Software timer handle
 * @return      : None
 */
bool StartSwTimer(uint64_t ullTimeout, void *pvSwTimerHandler)
{
    bool bRetVal = false;

    if(pdTRUE == xTimerStart((TimerHandle_t) pvSwTimerHandler ,pdMS_TO_TICKS(ullTimeout)))
    {
        printf("DEBUG : Timer Started \n\r");
        bRetVal = true;
    }
 
    else
    {
        printf("ERROR : Timer Failed \n\r");
    }

    return bRetVal;
}
 
/**
 * @brief       : Check timer is active
 * @param[in]   : pvSwTimerHandler - Software timer handle
 * @return      : true for success
 */
bool IsSwTimerActive(void *pvSwTimerHandler)
{
    bool bRetVal = false;
 
    if(xTimerIsTimerActive((TimerHandle_t) pvSwTimerHandler) == pdTRUE)
    {
        bRetVal =true;
    }
 
    return bRetVal;
 
}

/**
 * @brief       : Restart software timer
 * @param[in]   : pvSwTimerHandler - Software timer handle
 * @return      : true for success
 */
bool SwTimerRestart(void *pvSwTimerHandler)
{
    bool bRetVal = false;
   
    if(pdTRUE == xTimerReset((TimerHandle_t)pvSwTimerHandler, 0))
    {
        bRetVal = true;
    }
 
    return bRetVal;
 
}

/**
 * @brief       : Stop software timer
 * @param[in]   : pvSwTimerHandler - Software timer handle
 * @return      : true for success
 */
bool SwTimerStop(void *pvSwTimerHandler)
{
    bool bRetVal = false;
 
    if(pdTRUE == xTimerStop((TimerHandle_t)pvSwTimerHandler,0))
    {
        bRetVal = true;
    }
    else
    {
        printf("DEBUG:Timer Stop Failed");
    }
 
    return bRetVal;
}

/**
 * @brief       Converts a task state enumeration to a human-readable string.
 * @param[in]   state : The task state to be converted.
 * @return      : A string representing the task state.
 */
const char *pcGetTaskStateString(eTaskState state)
{
    switch (state)
    {
        case eRunning:   return "Running";
        case eReady:     return "Ready";
        case eBlocked:   return "Blocked";
        case eSuspended: return "Suspended";
        case eDeleted:   return "Deleted";
        case eInvalid:   return "Invalid";
        default:         return "Unknown";
    }
}

/**
 * @brief       Prints the details of all currently running tasks.
 * @details     This function fetches the system state for all tasks and prints details
 *              like task name, task handle, task state, and priority.
 */
void vPrintCurrentTaskDetails(void)
{
    // Get the number of tasks currently running
    UBaseType_t uxArraySize = uxTaskGetNumberOfTasks();
    
    // Allocate an array to hold the task details
    TaskStatus_t *pxTaskStatusArray;
    pxTaskStatusArray = pvPortMalloc(uxArraySize * sizeof(TaskStatus_t));

    if (pxTaskStatusArray != NULL)
    {
        // Get the system state - all tasks information
        uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, NULL);

        // Iterate through each task and print the details
        for (UBaseType_t i = 0; i < uxArraySize; i++)
        {
            printf("Task Name: %s, Task Handle: %p, Task State: %s Prio: %d\n\r", 
                    pxTaskStatusArray[i].pcTaskName, 
                    pxTaskStatusArray[i].xHandle, 
                    pcGetTaskStateString(pxTaskStatusArray[i].eCurrentState),
                    pxTaskStatusArray[i].uxCurrentPriority);
        }

        // Free the allocated memory
        vPortFree(pxTaskStatusArray);
    }
    else
    {
        printf("Memory allocation failed!\n");
    }
    OsDelay(10);
}

/**
 * @brief   : Enter critical section
 * @param   : None
 * @return  : None
 */
void EnterCriticalSection()
{
    portMUX_TYPE my_spinlock = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&my_spinlock);
}

/**
 * @brief   : Exit critical section
 * @param   : None
 * @return  : None
 */
void ExitCriticalSection()
{
    portMUX_TYPE my_spinlock = portMUX_INITIALIZER_UNLOCKED;
    portEXIT_CRITICAL(&my_spinlock);
}