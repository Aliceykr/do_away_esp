#ifndef USART_H
#define USART_H

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/uart.h"

/* UART1 引脚定义 (ESP32-S3) */
#define USART1_TX_IO      (17)
#define USART1_RX_IO      (18)
#define USART1_BAUD_RATE  (115200)
#define USART1_BUF_SIZE   (1024)

/**
 * @brief 初始化 USART
 *
 * @param queue 接收命令的队列句柄
 * @return esp_err_t 初始化结果
 */
esp_err_t usart_init(QueueHandle_t queue);

/**
 * @brief 获取命令队列句柄
 *
 * @return QueueHandle_t 命令队列
 */
QueueHandle_t usart_get_queue(void);

/**
 * @brief 通过串口发送字符串
 *
 * @param data 要发送的数据
 * @param len 数据长度
 * @return esp_err_t 发送结果
 */
esp_err_t usart_send_data(const char *data, size_t len);

#endif /* USART_H */
