#ifndef _IPC_H
#define _IPC_H

#include <stdbool.h>
#include <stdint.h>

// #define USE_CMDRESP_SEM
// #define Ring_Buf
#define SYSTEM_TIMER
#define LB_EVENT_WIFI_CONNECTION    (1 << 0)
#define LB_EVENT_MODE_BUTTON        (1 << 1)
#define LB_EVENT_POWER_BUTTON       (1 << 2)
#define LB_EVENT_BLE_CONNECTED      (1 << 3)
#define LB_EVENT_NOTIFY_ENABLED     (1 << 4)
#define LB_EVENT_CONFIG_UPDATED     (1 << 5)
#define LB_EVENT_HTTP_DATA_RCVD     (1 << 6)
#define LB_EVENT_DWNLD_CMPLTD       (1 << 7)
#define LB_EVENT_SYSTEM_BUSY        (1 << 8)
#define LB_EVENT_FILE_IO_ERROR      (1 << 9)
#define LB_EVENT_SYSQ_BUSY          (1 << 10)
#define LB_EVENT_INTERNET_OK        (1 << 11)
#define LB_EVENT_EEPROM_STATUS      (1 << 12)
#define LB_EVENT_WIFI_BLOCK_CONN    (1 << 13)
#define LB_EVENT_PLAY_EFFECTS       (1 << 14)
#define LB_EVENT_I2S_INIT_OK        (1 << 15)
#define LB_EVENT_PLAYBACK_BUSY      (1 << 16)
#define LB_EVENT_POWER_DOWN         (1 << 17)
#define LB_EVENT_MODE_SWITCH        (1 << 18)
#define LB_EVENT_SDCARD_BUSY        (1 << 19)
#define LB_EVENT_ALARM_SET          (1 << 20)

void* GetCmdQ();
void* GetSystemQ();
bool CreateCommandQ();
bool CreateSystemQ();
bool SendToCommandQ(uint8_t* pucData, uint32_t ulLength);
bool SendToSystemQ(uint8_t* pucData, uint32_t ulLength);
bool ReadFromCommandQ(void *pvData);
bool ReadFromSystemQ(void *pvData);
void* GetLullaBearEvents();
bool CreateLullaBearEvents();
bool SetLullabearEvent(uint32_t ulBitsSet);
bool ResetLullabearEvent(uint32_t ulBitsClear);
bool NotifyLullabearEvents(uint32_t ulEvents);
bool StopFactoryResetTimer();
bool CreateFactoryResetTimer();
bool StartFactoryResetTimer(uint64_t ullTimeout);
bool GetFlag();
void SetFlag(bool flagValue);
bool CreateSystemTimer();
bool ResetSystemTimer();
bool StartSystemTimer(uint64_t ullTimeout);
void FeedTaskWatchDog();
bool CreateUartQ();
bool SendToUartQ(uint8_t* pucData, uint32_t ulLength);
bool ReadFromUartQ(void *pvData);
void DeleteUartQ();
bool GetFlagNtp();
void SetFlagNtp(bool flagValue);
bool NtpTimer();
bool StartNTPTimer(uint64_t ullTimeout);
bool StopNTPTimer();
void SetGeneralTimer(uint64_t ullCount);
uint64_t GetGeneralTimerValue();
void SetSleepTimer(uint64_t ullSlpCount);
uint64_t GetSleepTimer();
#ifdef USE_CMDRESP_SEM
bool CreateCmdRespLock();
bool LockCmdRespResource();
bool UnLockCmdRespRessource();
bool CheckForResource();
#endif

#endif 
// EOF