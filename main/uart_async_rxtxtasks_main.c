/* UART asynchronous example, that uses separate RX and TX tasks

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"

#include "string.h"
#include "driver/gpio.h"

// ADDING 
#include "OS.h" // in e:/espressif/v5.4.1/esp-idf/components/wpa_supplicant/port/include/os.h
#include "pr_uart.h"

void* xQueue;
char* pucBuffer;
void* pRoot = NULL;
void* uart_task_handle = NULL;
void* uart2_task_handle = NULL;
char uart6_buffer[512] = {0};

typedef struct 
{
    float current;
    float volatge;
    int freq;
    char name[30];
}EspDataStruct_t;

void app_main(void)
{
    EspDataStruct_t dummyData ={
        .current = 1.8,
        .volatge = 3.3,
        .freq = 50,
        .name = "Mitesh"
    };
    Init_UART();
    uint8_t ucBuffer[5] = {0};
    xQueueCreate(1, 256);

    if (sizeof(dummyData) <= sizeof(uart6_buffer)) {
        snprintf(uart6_buffer, sizeof(uart6_buffer), "curr:%f,vol:%f,freq:%d,name:%s",dummyData.current, dummyData.volatge, dummyData.freq,dummyData.name);
        printf("snprintf %s",uart6_buffer);
    }
   
//    if(xTaskCreate(uart_read_task, "uart_read_task", 4096, NULL, configMAX_PRIORITIES - 1, NULL) && xTaskCreate(uart_write_task, "uart_write_task", 4096, NULL, configMAX_PRIORITIES - 2, NULL))
   if(xTaskCreate(uart_read_task, "uart_read_task", 4096, NULL, configMAX_PRIORITIES - 1, NULL))
    {
        //xTaskCreate(uart_write_task, "uart_write_task", 4096, NULL, configMAX_PRIORITIES - 2, NULL);
        printf("UART task created\n\r");
    } 
    else
    {
        printf("UART task not created\n\r");
    } 

    while(1)
    {
        //   if(ReadFromUartQ(uart6_buffer))
        //   {
          //  printf("Data Popped %s\n\r",uart6_buffer);
          uart_write_task((const char*)uart6_buffer, strlen((char *)uart6_buffer));
         // }
         // pucBuffer = GetJson(pRoot);  // BLE
          vTaskDelay(pdMS_TO_TICKS(100));
         
    }
}
