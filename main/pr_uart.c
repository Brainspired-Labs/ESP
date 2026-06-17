
/**
 * @file           : uart.c
  * @brief          : To establish connection between ESP and STM32
  * @author         : Govind Mahesh
  * @date           : 21-01-2025
 */

/* ------------------------------------------------ Includes ---------------------------------------------------------------*/

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/uart.h"
#include "pr_uart.h"
#include "BLEServer.h"
#include "esp_log.h"
#include "string.h"
#include "inttypes.h"
#include "IPC.h"

static QueueHandle_t s_uart1_event_q = NULL;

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
 * Event-driven UART receive for STM32 heartbeat packets.
 *
 * The ESP-IDF UART driver raises events (UART_DATA, UART_FRAME_ERR, etc.)
 * via interrupt into s_uart1_event_q.  This task blocks on that queue so it
 * wakes up the instant bytes arrive — no polling, no fixed timeout burning CPU.
 *
 * Diagnostic events:
 *   UART_FRAME_ERR  → baud-rate mismatch (ESP expects 115200)
 *   UART_FIFO_OVF   → bytes arriving faster than we can read
 *   UART_BUFFER_FULL→ ring buffer exhausted; increase BUF_SIZE
 */
#define LINE_BUF_SIZE     512
#define STM_HB_TIMEOUT_MS 1500   /* 3× the expected 500 ms period */

void uart_read_task(void *arg) {
    uart_event_t   event;
    static uint8_t chunk[256];
    static char    line_buf[LINE_BUF_SIZE];
    int            line_len  = 0;
    TickType_t     last_hb   = xTaskGetTickCount();
    bool           ever_rx   = false;
    uint32_t       raw_bytes = 0;

    ESP_LOGI(TAG, "uart_read_task started — blocked on UART event queue");

    while (1) {
        /* Block until a UART event arrives or the HB watchdog timeout expires */
        if (xQueueReceive(s_uart1_event_q, &event, pdMS_TO_TICKS(STM_HB_TIMEOUT_MS))) {

            switch (event.type) {

            case UART_DATA: {
                int n = uart_read_bytes(UART_NUM_1, chunk,
                                        event.size, portMAX_DELAY);
                if (n <= 0) break;

                raw_bytes += (uint32_t)n;
                if (!ever_rx) {
                    ESP_LOGI(TAG, "[STM-RX] First bytes received — UART link is alive");
                    ever_rx = true;
                }

                for (int i = 0; i < n; i++) {
                    char c = (char)chunk[i];
                    if (c == '\n') {
                        if (line_len > 0) {
                            line_buf[line_len] = '\0';
                            if (ble_forward_stm_data(line_buf, (size_t)line_len)) {
                                last_hb   = xTaskGetTickCount();
                                raw_bytes = 0;
                            } else {
                                ESP_LOGW(TAG, "[STM-RX] unparseable (%d bytes): %.*s",
                                         line_len, line_len, line_buf);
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
                break;
            }

            case UART_FRAME_ERR:
                ESP_LOGW(TAG, "[STM-RX] Frame error — baud rate mismatch? "
                              "ESP expects 115200, check STM32 USART6");
                break;

            case UART_FIFO_OVF:
                ESP_LOGW(TAG, "[STM-RX] FIFO overflow — flushing");
                uart_flush_input(UART_NUM_1);
                xQueueReset(s_uart1_event_q);
                line_len = 0;
                break;

            case UART_BUFFER_FULL:
                ESP_LOGW(TAG, "[STM-RX] Ring buffer full — flushing (increase BUF_SIZE)");
                uart_flush_input(UART_NUM_1);
                xQueueReset(s_uart1_event_q);
                line_len = 0;
                break;

            default:
                break;
            }
        }

        /* Runs either after an event OR after the queue timeout —
         * either way, check whether HBs have gone silent */
        if (ever_rx &&
            (xTaskGetTickCount() - last_hb) > pdMS_TO_TICKS(STM_HB_TIMEOUT_MS)) {
            if (raw_bytes == 0) {
                ESP_LOGW(TAG, "[STM-RX] No UART traffic for >%d ms — "
                              "check wiring / STM32 running",  STM_HB_TIMEOUT_MS);
            } else {
                ESP_LOGW(TAG, "[STM-RX] UART active (%"PRIu32" bytes) "
                              "but no valid HB — check JSON format", raw_bytes);
            }
            last_hb = xTaskGetTickCount();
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

    /* 20-event queue so interrupt-driven events don't get dropped */
    uart_driver_install(UART_NUM_1, BUF_SIZE * 2, 0, 20, &s_uart1_event_q, 0);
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


