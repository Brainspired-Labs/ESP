/**
 * @file    : IPC.c
 * @author  : Govind Mahesh
 * @date    : 17-12-2024
 */

/******************************************************INCLUDES*******************************************************/

#include "OS.h"
#include "IPC.h"
#include <stdio.h>
#include <string.h>

/***********************************************************Private Variables************************************************ */

void *pCommandQ = NULL;
void *pSystemQ = NULL;
void *psUartQ = NULL;
void *pLullaBearEvents = NULL;
void *CmdRespSem = NULL;
void *pvSwTimer = NULL;
void *pvSwTimerNtp = NULL;
void *pvSysTmr = NULL;
static bool bFlag = false;
bool HwTimerFlag = false;
static uint64_t ullTimerCount = 0;
static uint64_t ullSysSlpCount = 0;

/**********************************************************Function Definitions*********************************************** */
#ifdef USE_CMDRESP_SEM
/**
 * @brief   : Create CommandResponse Semaphore
 * @param   : None
 * @return  : true for success
 */
bool CreateCmdRespLock()
{
    bool bRetVal = false;
    bRetVal = OsSemaphoreCreate(&CmdRespSem);
    return bRetVal;
}

/**
 * @brief   : Lock CommandResponse Semaphore
 * @param   : None
 * @return  : true for success
 */
bool LockCmdRespResource()
{
    bool bRetVal = false;
    bRetVal = OsSemaphoreTake(CmdRespSem);
    return bRetVal;
}

/**
 * @brief   : Unlock CommandResponse Semaphore
 * @param   : None
 * @return  : true for success
 */
bool UnLockCmdRespRessource()
{
    bool bRetVal = false;
    bRetVal = OsSemaphoreGive(CmdRespSem);
    return bRetVal;
}

/**
 * @brief   : Check if resource is available
 * @param   : None
 * @return  : true for success
 */
bool CheckForResource()
{
    bool bRetVal = false;
    bRetVal = OsSemaphoreIsAvailable(CmdRespSem);
    return bRetVal;
}
#endif
/**
 * @brief   : Get command Q handle
 * @param   : None
 * @return  : command Q handle
 */
void* GetCmdQ()
{
    return pCommandQ;
}
#ifdef NTP
/**
 * @brief       : This function sets the value for a general timer count.
 * @param[in]   : ullCount - The value to be set for the timer count.
 * @param[out]  : None
 * @return      : None
 */
void SetGeneralTimer(uint64_t ullCount)
{
    ullTimerCount = ullCount;
}

/**
 * @brief       : This function retrieves the current value of the general timer count.
 * @param[in]   : None
 * @param[out]  : Returns the current value of the general timer count.
 * @return      : uint64_t - The current value of the general timer count.
 */
uint64_t GetGeneralTimerValue()
{
    return ullTimerCount;
}

/**
 * @brief       : This function sets the value for the sleep timer count.
 * @param[in]   : ullSlpCount - The count value to set for the sleep timer.
 * @param[out]  : None
 * @return      : None
 */
void SetSleepTimer(uint64_t ullSlpCount)
{
    ullSysSlpCount = ullSlpCount;
}

/**
 * @brief       : This function returns the current value of the sleep timer count.
 * @param[in]   : None
 * @param[out]  : Returns the current sleep timer count stored in `ullSysSlpCount`.
 * @return      : uint64_t - The current sleep timer count value.
 */
#endif //NTP
uint64_t GetSleepTimer()
{
    return ullSysSlpCount;
}

/**
 * @brief   :   Get system Q handle
 * @param   :   None
 * @return  :   System Q handle
 */
void* GetSystemQ()
{
    return pSystemQ;
}

/**
 * @brief   : Get Lullabear events
 * @param   : None
 * @return  : Lullabear event
 */
void* GetLullaBearEvents()
{
    return pLullaBearEvents;
}

/**
 * @brief   : Create a Effects Q
 * @param   : None
 * @return  : true for success
 */
bool CreateUartQ()
{
    bool bRetVal = false;

#ifdef Ring_Buf
    if (CreateCircularBuffer(&pCommandQ, 300))
    {
        bRetVal = true;
    } 
#else
    if (OsQueueCreate(5, 512, &psUartQ))
    {
        bRetVal = true;
    }
#endif
    return bRetVal;
}

/**
 * @brief       : Create system Q(circuilar Q)
 * @param       : None
 * @return      : true for success 
 */
bool CreateSystemQ()
{
    bool bRetVal = false;
#ifdef Ring_Buf
    if (CreateCircularBuffer(&pSystemQ, 300)) //This is a hack might change later
    {
        bRetVal = true;
    }
#else
    if (OsQueueCreate(3, 300, &pSystemQ))
    {
        bRetVal = true;
    }
#endif
    return bRetVal;
}

/**
 * @brief   : Create a command Q
 * @param   : None
 * @return  : true for success
 */
bool CreateCommandQ()
{
    bool bRetVal = false;

#ifdef Ring_Buf
    if (CreateCircularBuffer(&pCommandQ, 300))
    {
        bRetVal = true;
    } 
#else
    if (OsQueueCreate(1, 300, &pCommandQ))
    {
        bRetVal = true;
    }
#endif
    return bRetVal;
}

/**
 * @brief       : This function feeds the watchdog by yielding the task.
 * @param[in]   : None
 * @param[out]  : None
 * @return      : None
 */
void FeedTaskWatchDog()
{
    OsTaskYield();
}

/**
 * @brief       : Sending data to system Q
 * @param [in]  : pucData - Data to be send to Q
 * @param [in]  : ulLength - Length of data
 * @return      : true for success
 */
bool SendToSystemQ(uint8_t* pucData, uint32_t ulLength)
{
    bool bRetVal = false;

#ifdef Ring_Buf
    if (PushToCircuilarQ(pSystemQ, pucData, ulLength))
    {
        bRetVal = true;
    }
#else
    if (PushToQueue(pSystemQ, pucData))
    {
        bRetVal = true;
    }
#endif

    return bRetVal;
}

/**
 * @brief       : This function deletes the effects queue.
 * @param[in]   : None
 * @param[out]  : None
 * @return      : None
 */
void DeleteUartQ()
{
    // printf("Deleting Queue\n\r");
    OsQueueDelete(&psUartQ);
    psUartQ = NULL;
    OsDelay(10);
}

/**
 * @brief       : Sending command from App to Effects Q
 * @param [in]  : pucData - Data to send to Q
 * @param [in]  : ulLength - Length of data
 * @return      : true for success
 */
//bool SendToUartQ(uint8_t* pucData, uint32_t ulLength) ORI
 bool SendToUartQ(uint8_t* pucData, uint32_t ulLength)
{
    bool bRetVal = false;

#ifdef Ring_Buf
    if (PushToCircuilarQ(pCommandQ, pucData, ulLength))
    {
        bRetVal = true;
    }
#else
    if (PushToQueue(psUartQ, pucData))
    {
        bRetVal = true;
    }
#endif

    return bRetVal;
}

/**
 * @brief       : Read From Effects Q
 * @param [out] : pcData - buffer to read
 * @return      : true for success
 */
bool ReadFromUartQ(void *pvData)
{
    bool bRetVal = false;
    uint32_t ulLength = 0;

#ifdef Ring_Buf
    if (PopFromCircuilarQ(psUartQ, &ulLength, pvData))
    {
        bRetVal = true;
    }
#else
    if (PopFromQueue(psUartQ, pvData))
    {
        bRetVal = true;
    }
#endif
    return bRetVal;
}

/**
 * @brief       : Sending command from App to Command Q
 * @param [in]  : pucData - Data to send to Q
 * @param [in]  : ulLength - Length of data
 * @return      : true for success
 */
bool SendToCommandQ(uint8_t* pucData, uint32_t ulLength)
{
    bool bRetVal = false;

#ifdef Ring_Buf
    if (PushToCircuilarQ(pCommandQ, pucData, ulLength))
    {
        bRetVal = true;
    }
#else
    if (PushToQueue(pCommandQ, pucData))
    {
        bRetVal = true;
    }
#endif

    return bRetVal;
}

/**
 * @brief       : Read From System Circuilar Q
 * @param [out] : pcData - buffer to read
 * @return      : true for success
 */
bool ReadFromSystemQ(void *pvData)
{
    bool bRetVal = false;
    uint32_t ulLength = 0;

#ifdef Ring_Buf
    if (PopFromCircuilarQ(pSystemQ, &ulLength, pvData))
    {
        bRetVal = true;
    }
#else
    if (PopFromQueue(pSystemQ, pvData))
    {
        bRetVal = true;
    }
#endif
    return bRetVal;
}

/**
 * @brief       : Read from Command ring buffer
 * @param[out]  : pcData - Data to read
 * @return      : true for success 
 */
bool ReadFromCommandQ(void *pvData)
{
    bool bRetVal = false;
    uint32_t ulLength = 0;

#ifdef Ring_Buf
    if (PopFromCircuilarQ(pCommandQ, &ulLength, pcData))
    {
        bRetVal = true;
    }
#else
    if (PopFromQueue(pCommandQ, pvData))
    {
        bRetVal = true;
    }
#endif

    return bRetVal;
}

/**
 * @brief   : Create LullabearEvents
 * @param   : None
 * @return  : true for success
 */
bool CreateLullaBearEvents()
{
    bool bRetVal = false;

    if (OsEventCreate(&pLullaBearEvents))
    {
        bRetVal = true;
    }    

    return bRetVal;
}

/**
 * @brief       : Setting LB events
 * @param[in]   : ulBitsSet - bits to set
 * @return      : true for success
 */
bool SetLullabearEvent(uint32_t ulBitsSet)
{
    bool bRetVal = false;

    if (pLullaBearEvents)
    {
        bRetVal = OsEventSetBit(pLullaBearEvents, ulBitsSet);
    }

    return bRetVal;
}

/**
 * @brief       : resets LB events
 * @param[in]   : ulBitsClear - bits to clear
 * @return      : true for success
 */
bool ResetLullabearEvent(uint32_t ulBitsClear)
{
    bool bRetVal = false;

    if (pLullaBearEvents)
    {
        bRetVal = OsClearEventBits(pLullaBearEvents, ulBitsClear);
    }

    return bRetVal;
}

/**
 * @brief       : Notify a LB event
 * @param[in]   : ulEvents - Events to notify
 * @return      : Event success/failed
 */
bool NotifyLullabearEvents(uint32_t ulEvents)
{
    bool bRetVal = false;

    bRetVal = WaitForOsEvents(pLullaBearEvents, ulEvents);

    return bRetVal;
}


#ifdef NTP
/**
 * @brief   : Getting Button detect flag
 * @param   : None
 * @return  : Flag status
 */
bool GetFlag()
{
    return bFlag;
}


/**
 * @brief   : Getting Button detect flag for NTP
 * @param   : None
 * @return  : Flag status
 */
bool GetFlagNtp()
{
    return HwTimerFlag;
}


/**
 * @brief   : Setting button press flag
 * @param   : flagvalue - Button detect value
 * @return  : None
 */
void SetFlag(bool flagValue)
{
    bFlag = flagValue;
}

/**
 * @brief   : Setting button press flag NTP
 * @param   : flagvalue - Button detect value
 * @return  : None
 */
void SetFlagNtp(bool flagValue)
{
    HwTimerFlag = flagValue;
}
#endif //NTP
/**
 * @brief   : Timer Callback 
 */
void TimerCb(const char *arg)
{
    SetFlag(true);

    if (strcmp("SYS_TMR", arg) == 0)
    {
        // GototDeepSleep();
    }
    
    //printf("timername = %s\n\r",arg);
}

#ifdef NTP
/**
 * @brief   : Timer Callback for Ntp
 */
void TimerCbNtp(const char *arg)
{
    HwTimerFlag = true;
    ullTimerCount++;
    ullSysSlpCount++;
    // printf("timer hit\n\r");
}
#endif //NTP

/**
 * @brief   : Stop Factory Reset Timer
 * @param   : None
 * @return  : true for success
 */
bool StopFactoryResetTimer()
{
    bool bRetVal = false;

    if (SwTimerStop(pvSwTimer))
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief   : Create a system timer
 * @param   : None
 * @return  : true for success
 */
bool CreateSystemTimer()
{
    bool bRetval = false;

    if(!CreateSwTimer(&pvSysTmr, "SYS_TMR", TimerCb, 180000, false))  
    {
        printf("ERROR : Software Timer Not created\n\r");
    }
    else
    {
        bRetval = true;
    }

    return bRetval;
}

/**
 * @brief   : Create factory reset timer
 * @param   : None
 * @return  : true for success
 */
bool CreateFactoryResetTimer()
{
    bool bRetval = false;

    if(!CreateSwTimer(&pvSwTimer, "RST_TMR", TimerCb, 6000, false))  
    {
        printf("ERROR : Software Timer Not created\n\r");
    }
    else
    {
        bRetval = true;
    }

    return bRetval;
}
#ifdef ENABLE_NTP
/**
 * @brief   : Create Ntp timer
 * @param   : None
 * @return  : true for success
 */
bool NtpTimer()
{
    bool bRetval = false;

    if(!CreateSwTimer(&pvSwTimerNtp, "NTP_TMR", TimerCbNtp, 1000, true))  
    {
        printf("ERROR : Software Timer Not created\n\r");
    }
    else
    {
        printf("DEBUG : Timer 2 hit\n\r");
        bRetval = true;
    }

    return bRetval;
}
#endif //NTP

/**
 * @brief   : Stop Factory Reset Timer
 * @param   : None
 * @return  : true for success
 */
bool StopNTPTimer()
{
    bool bRetVal = false;

    if (SwTimerStop(pvSwTimerNtp))
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       : Start factory reset timer
 * @param[in]   : ullTimeout - timeout
 * @return      : true for success
 */
bool StartNTPTimer(uint64_t ullTimeout)
{
    bool bRetVal = false;

    if (StartSwTimer(ullTimeout, pvSwTimerNtp))
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       : Start factory reset timer
 * @param[in]   : ullTimeout - timeout
 * @return      : true for success
 */
bool StartFactoryResetTimer(uint64_t ullTimeout)
{
    bool bRetVal = false;

    if (StartSwTimer(ullTimeout, pvSwTimer))
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief       : Start system timer
 * @param[in]   : ullTimeout - timeout
 * @return      : true for success
 */
bool StartSystemTimer(uint64_t ullTimeout)
{
    bool bRetVal = false;

    if (StartSwTimer(ullTimeout, pvSysTmr))
    {
        bRetVal = true;
    }

    return bRetVal;
}

/**
 * @brief   : Reset system timer
 * @param   : None
 * @return  : true for success
 */
bool ResetSystemTimer()
{
    bool bRetVal = false;

    if (SwTimerRestart(pvSysTmr))
    {
        bRetVal = true;
    }

    return bRetVal;
}