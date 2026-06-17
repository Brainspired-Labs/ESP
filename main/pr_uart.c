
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
#include "BLEServer.h"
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
/*
 * Accumulates bytes from STM32 (UART1) into a line buffer.
 * Dispatches each complete \n-terminated line to ble_forward_stm_data().
 * Lines longer than LINE_BUF_SIZE-1 are silently discarded.
 * Logs a warning if no valid heartbeat is received within STM_HB_TIMEOUT_MS.
 */
#define LINE_BUF_SIZE       512
#define STM_HB_TIMEOUT_MS   1500   /* 3× the expected 500 ms period */

void uart_read_task(void *arg) {
    static uint8_t chunk[256];
    static char    line_buf[LINE_BUF_SIZE];
    int            line_len   = 0;
    TickType_t     last_hb    = xTaskGetTickCount();
    bool           ever_rx    = false;   /* suppress timeout until first HB */

    ESP_LOGI(TAG, "uart_read_task started — waiting for STM32 heartbeat");
    while (1) {
        int n = uart_read_bytes(UART_NUM_1, chunk, sizeof(chunk), pdMS_TO_TICKS(100));

        for (int i = 0; i < n; i++) {
            char c = (char)chunk[i];
            if (c == '\n') {
                if (line_len > 0) {
                    line_buf[line_len] = '\0';
                    if (ble_forward_stm_data(line_buf, (size_t)line_len)) {
                        last_hb  = xTaskGetTickCount();
                        ever_rx  = true;
                    }
                }
                line_len = 0;
            } else if (c != '\r') {
                if (line_len < LINE_BUF_SIZE - 1) {
                    line_buf[line_len++] = c;
                } else {
                    ESP_LOGW(TAG, "[STM-RX] line overflow — discarding");
                    line_len = 0;
                }
            }
        }

        /* Heartbeat timeout check */
        if (ever_rx &&
            (xTaskGetTickCount() - last_hb) > pdMS_TO_TICKS(STM_HB_TIMEOUT_MS)) {
            ESP_LOGW(TAG, "[STM-RX] No heartbeat for >%d ms — check STM32 UART",
                     STM_HB_TIMEOUT_MS);
            last_hb = xTaskGetTickCount();   /* reset so warning fires once per gap */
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


