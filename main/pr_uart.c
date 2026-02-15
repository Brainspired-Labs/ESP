
/**
 * @file           : uart.c
  * @brief          : To establish connection between ESP and STM32
  * @author         : Govind Mahesh
  * @date           : 21-01-2025
 */

/* ------------------------------------------------ Includes ---------------------------------------------------------------*/

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "pr_uart.h"
#include "esp_log.h"
#include "string.h"
#include "IPC.h"

/* -------------------------------------------------Private define ------------------------------------------------------------*/
// send data to STM
#define UART_PORT_NUM      UART_NUM_1
#define UART_BAUD_RATE     115200   //use 9600 if communication not proper
#define UART_TX_PIN        17 // GPIO17 TX
#define UART_RX_PIN        16 // GPIO16 RX
#define BUF_SIZE           1024
#define DUMMY_DATA         "Hello STM32!\n"  // Dummy data to send
#define DUMMY_INTERVAL_MS  1000

// send data to UART
#define UART_PORT_NUM      UART_NUM_2
//#define UART_BAUD_RATE     9600
#define UART_TX_DISPLAY_PIN 43 // TX pin
#define UART_RX_DISPLAY_PIN 44 // RX pin
//#define BUF_SIZE           1024
#define DUMMY_DATA         "Hello STM32_DISPLAY!\n"  // Dummy data to send
//#define DUMMY_INTERVAL_MS  1000

static const char *TAG = "ESP32_UART";

/* ----------------------------------------------- Private typedef --------------------------------------------------------*/

/* ----------------------------------------------- Private macro -------------------------------------------------------------*/

/* ----------------------------------------------- Private variables ---------------------------------------------------------*/

/* ------------------------------------------------- Private Functions -----------------------------------------------------*/
void uart_write_task(const char* data, int len,  int port)
{
    int bytes_written=0;
    if (data == NULL || len <= 0) {
        printf("ERROR : UART DATA FROM BLE IS EMPTY");
        return;
    }
    if (port==0) { //TO STM
        bytes_written = uart_write_bytes(UART_NUM_1, data, len);
        printf("\nUART_send dataSTM: %s, len: %d, strlen: %d",data, len, strlen(data));
   } else if (port==1) { //TO DISPLAY
        bytes_written = uart_write_bytes(UART_NUM_2, data, strlen(data)); //COMMENTED TO CHECK STM. to uncomment when done.
        printf("\nUART_send dataDISP: %s",data);
   } 
   
   
    if (bytes_written < 0) 
    {
        printf("ERROR : UART SEND ");
    }
}
void uart_read_task(void *arg) {
    uint8_t data[BUF_SIZE] = {0};
    printf("DEBUG : entered task uart main\n\r");
    while (1) {
        // Read data from UART
        int len = uart_read_bytes(UART_NUM_1, data, BUF_SIZE - 1, pdMS_TO_TICKS(1000));
        if (len > 0) {
            data[len] = '\0'; // Null-terminate received data
            ESP_LOGI(TAG, "\nread_data: %s", data);
            
            // Echo back the received data
            //uart_write_bytes(UART_PORT_NUM, (const char *)data, len); /COMMENTED TO PREVENT GARBAGE VALUES
        }
    }
}
void dummy_task(void *arg) {
    printf("DEBUG : entered task dummy\n\r");
    while (1) {
        // Send dummy data
        //uart_write_task((const char*)DUMMY_DATA, strlen(DUMMY_DATA));
        ESP_LOGI(TAG, "Sent: %s", DUMMY_DATA);
        

        // Wait for the specified interval
        vTaskDelay(pdMS_TO_TICKS(DUMMY_INTERVAL_MS));
    }
}
//UART_NUM_1
void Init_UART(void) 
{
    // Configure UART
      uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    // INIT UART1: TO STM
   /* uart_driver_install(UART_PORT_NUM, BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_PORT_NUM, &uart_config);
    uart_set_pin(UART_PORT_NUM, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);*/ //PREV

    uart_driver_install(UART_NUM_1, BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_1, &uart_config);
    uart_set_pin(UART_NUM_1, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    
    // INIT UART1: TO DISPLAY
    uart_driver_install(UART_NUM_2, BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_NUM_2, &uart_config);
    uart_set_pin(UART_NUM_2, UART_TX_DISPLAY_PIN, UART_RX_DISPLAY_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    CreateUartQ(); // commented on error

    // Start UART task
    // xTaskCreate(uart_task, "uart_task", 4096, NULL, 5, NULL);
}


