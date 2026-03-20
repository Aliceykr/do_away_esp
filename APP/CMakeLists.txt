idf_component_register(SRCS "wifi.c" "usart.c"
                    INCLUDE_DIRS "."
                    REQUIRES nvs_flash esp_wifi esp_event esp_netif driver freertos)
