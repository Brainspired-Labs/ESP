#pragma once

#include "esp_err.h"

esp_err_t ble_nvs_init(void);
esp_err_t ble_server_init(void);
void      ble_send_heartbeat(void);
