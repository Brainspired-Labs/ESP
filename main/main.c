/*
 * SPDX-FileCopyrightText: 2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_bt.h"

#include "BLEServer.h"
#include "IPC.h"
#include "Json.h"
#include "pr_uart.h"
#include "os.h"


void* xQueue;

void* uart_task_handle = NULL;
char uart6_buffer[512] = {0};

//comm stack. COMMENTED FOR NOW (22/5/25).
/*float stim_current=0;
int stim_frequency=0;
float stim_voltage=0;
int l_frequency=0;
int r_frequency=0;
int volume=0;
int l_volume=0;
int r_volume=0;

void init_commstack()   // initialize the comm stack & also allocate custom values.
{
    stim_current=0;
    stim_frequency=0;
    stim_voltage=0;
    l_frequency=0;
    r_frequency=0;
    volume=0;
    l_volume=0;
    r_volume=0;
}*/


void app_main(void)
{
    
    Init_UART();
    //nvs_flash_init();
    //ble_server_init(); 
    
    // from claude
    ESP_ERROR_CHECK(ble_nvs_init());
    ESP_ERROR_CHECK(ble_server_init());

    OsQueueCreate(1, 256, &xQueue);

    xTaskCreate(uart_read_task, "uart_rx", 4096, NULL, 4, &uart_task_handle);

   

    while(1)
    {
       
       char *tempsend="7";  //single number UART test

      // uart_write_task(tempsend, strlen(tempsend)); // send single number
     //  uart_write_task(json_str, strlen(json_str)); // send test json.   

     //not using this, directly sending the JSON string from BLEServer.
          /*if(ReadFromUartQ(uart6_buffer))  
          {
             printf("print ReadFromUartQ(uart6_buffer): %s\n",uart6_buffer);
             uart_write_task((const char*)uart6_buffer, strlen((char *)uart6_buffer)); //WORKING. Part of old code (RTOS). un-comment for using RTOS.
          }*/
   
    vTaskDelay(pdMS_TO_TICKS(100)); //PREV
   
}
}

