#include "usart.h"
#include "driver/uart.h"

static QueueHandle_t s_uart_queue = NULL;

esp_err_t usart_init(QueueHandle_t queue)
{
    s_uart_queue = queue;

    // 配置串口参数
    uart_config_t uart_config = {
        .baud_rate = USART1_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };

    // 安装串口驱动，将事件队列传递给调用者
    ESP_ERROR_CHECK(uart_param_config(UART_NUM_1, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(UART_NUM_1, USART1_TX_IO, USART1_RX_IO,
                                  UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_1, USART1_BUF_SIZE * 2,
                                         USART1_BUF_SIZE * 2, 10, &s_uart_queue, 0));

    return ESP_OK;
}

QueueHandle_t usart_get_queue(void)
{
    return s_uart_queue;
}

esp_err_t usart_send_data(const char *data, size_t len)
{
    if (data == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    return uart_write_bytes(UART_NUM_1, data, len);
}
