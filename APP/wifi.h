#ifndef WIFI_H
#define WIFI_H

#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/**
 * @brief WiFi 模块初始化
 *
 * 初始化 NVS、网络接口、事件循环和 WiFi Station 模式
 *
 * @param cmd_queue 串口命令队列，用于接收 "connect wifi" 命令
 * @return esp_err_t 初始化结果
 */
esp_err_t wifi_init(QueueHandle_t cmd_queue);

/**
 * @brief WiFi 连接状态回调函数类型
 */
typedef void (*wifi_connect_status_cb_t)(bool connected, const char *ip_str);

/**
 * @brief 注册 WiFi 连接状态回调
 *
 * @param callback 回调函数
 */
void wifi_register_status_callback(wifi_connect_status_cb_t callback);

#endif /* WIFI_H */
