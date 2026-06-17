#pragma once

#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

esp_err_t ble_nvs_init(void);
esp_err_t ble_server_init(void);
void      ble_send_heartbeat(void);

/* Called by uart_read_task when a complete line arrives from STM32.
   Returns true if the line was a valid HB packet. */
bool      ble_forward_stm_data(const char *line, size_t len);
