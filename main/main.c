#include <stdio.h>
#include "wifi.h"
#include "usart.h"
#include "esp_log.h"
#include "driver/uart.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    // 创建命令队列
    QueueHandle_t cmd_queue = xQueueCreate(10, sizeof(uart_event_t));
    if (cmd_queue == NULL) {
        ESP_LOGE(TAG, "创建命令队列失败");
        return;
    }

    // 初始化串口
    esp_err_t ret = usart_init(cmd_queue);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "串口初始化失败");
        return;
    }

    // 初始化 WiFi 模块
    ret = wifi_init(cmd_queue);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi 初始化失败");
        return;
    }

    ESP_LOGI(TAG, "Ready");
}
