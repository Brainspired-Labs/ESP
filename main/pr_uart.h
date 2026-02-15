
/**
 * @file    : uart.h
 * @brief   : uart Handler source file
 * @author  : Govind Mahesh
 * @date    : 21-01-2025
 */

/****************************************************INCLUDES****************************************************** */
#include <stdbool.h>
#include <stdint.h>

// #define MONITOR_HEAP
/****************************************************TYPEDEFS****************************************************** */

/************************************************FUNCTION DEFINITION*********************************************** */

void Init_UART(void);
// void uart_task(void *arg);
// void UartWrite(const char* data, int len);
void uart_read_task(void *arg);
void uart_write_task(const char* data, int len, int port);
void dummy_task(void *arg);