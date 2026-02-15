file(GLOB_RECURSE srcs "main.c" "BLE.c" "json.c" "IPC.c" "OS.c" "pr_uart.c" "src/*.c")

idf_component_register(SRCS "BLEServer.c" "Json.c" "${srcs}"
                       INCLUDE_DIRS "./include")
