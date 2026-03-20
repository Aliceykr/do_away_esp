#include <string.h>
#include "wifi.h"
#include "usart.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CMD_CONNECT   "connect"

static const char *TAG = "WIFI";
static wifi_connect_status_cb_t s_status_callback = NULL;
static bool s_wifi_started = false;
static bool s_connecting = false;  // 标记是否正在等待连接结果
static bool s_wifi_connected = false;  // 标记WiFi是否已连接成功

/**
 * @brief WiFi 事件处理回调函数
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_connecting) {
            // 正在等待连接结果时断开，表示连接失败
            ESP_LOGW(TAG, "连接失败，请重新发送connect命令");
            usart_send_data("FAIL\n", 5);
            s_connecting = false;
        } else if (s_wifi_connected) {
            // 已连接成功后断开
            ESP_LOGI(TAG, "WiFi已断开");
            s_wifi_connected = false;
        }
        if (s_status_callback) {
            s_status_callback(false, NULL);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        char ip_str[16];
        snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&event->ip_info.ip));
        ESP_LOGI(TAG, "连接成功! IP地址: %s", ip_str);
        s_connecting = false;
        s_wifi_connected = true;

        // 通过串口发送IP地址
        usart_send_data(ip_str, strlen(ip_str));
        usart_send_data("\n", 1);

        if (s_status_callback) {
            s_status_callback(true, ip_str);
        }
    }
}

/**
 * @brief WiFi 命令处理任务
 * 接收格式: connect_ssid_password
 * 例如: connect_MyWiFi_12345678
 */
static void wifi_cmd_task(void *pvParameters)
{
    QueueHandle_t queue = (QueueHandle_t)pvParameters;
    uint8_t *data = (uint8_t *)malloc(256);

    while (1) {
        uart_event_t event;
        if (xQueueReceive(queue, (void *)&event, portMAX_DELAY)) {
            int len = uart_read_bytes(UART_NUM_1, data, 256, pdMS_TO_TICKS(100));
            if (len > 0) {
                // 去除换行符和回车符
                for (int i = 0; i < len; i++) {
                    if (data[i] == '\n' || data[i] == '\r') {
                        data[i] = '\0';
                        break;
                    }
                }

                // 检查命令格式: connect_ssid_password
                if (strncmp((char *)data, CMD_CONNECT "_", strlen(CMD_CONNECT "_")) == 0) {
                    char *cmd_data = (char *)data + strlen(CMD_CONNECT "_");

                    // 查找第一个下划线分隔符来分离ssid和password
                    char *separator = strchr(cmd_data, '_');
                    if (separator == NULL) {
                        ESP_LOGW(TAG, "命令格式错误，请使用: connect_ssid_password");
                        continue;
                    }

                    *separator = '\0';
                    char *ssid = cmd_data;
                    char *password = separator + 1;

                    if (strlen(ssid) == 0 || strlen(password) == 0) {
                        ESP_LOGW(TAG, "SSID或密码不能为空");
                        continue;
                    }

                    ESP_LOGI(TAG, "正在连接 WiFi: %s", ssid);

                    // 配置WiFi
                    wifi_config_t wifi_config = {
                        .sta = {
                            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
                        },
                    };
                    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
                    strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);

                    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
                    if (ret != ESP_OK) {
                        ESP_LOGW(TAG, "WiFi配置失败，正在重新等待接收命令...");
                        continue;
                    }

                    // 如果WiFi未启动，则启动
                    if (!s_wifi_started) {
                        ret = esp_wifi_start();
                        if (ret == ESP_OK) {
                            s_wifi_started = true;
                        } else {
                            ESP_LOGW(TAG, "WiFi启动失败，正在重新等待接收命令...");
                            continue;
                        }
                    } else {
                        // WiFi已启动，断开并重新连接
                        esp_wifi_disconnect();
                        vTaskDelay(pdMS_TO_TICKS(100));
                        ret = esp_wifi_connect();
                        if (ret != ESP_OK) {
                            ESP_LOGW(TAG, "WiFi连接失败，正在重新等待接收命令...");
                            continue;
                        }
                    }

                    // 设置连接状态为等待中
                    s_connecting = true;
                    ESP_LOGI(TAG, "WiFi连接命令已发送，等待连接结果...");

                    // 等待连接结果（成功或失败）
                    while (s_connecting) {
                        vTaskDelay(pdMS_TO_TICKS(500));
                    }

                    // 连接已完成
                    if (s_wifi_connected) {
                        // 连接成功，保持连接状态，跳过命令处理
                        ESP_LOGI(TAG, "WiFi已连接，继续保持连接...");
                    } else {
                        // 连接失败，重新等待新的connect命令
                        ESP_LOGI(TAG, "等待新的connect命令...");
                    }
                } else if (s_wifi_connected) {
                    // 已连接成功，忽略其他命令（也可以处理其他业务逻辑）
                    // 这里可以添加其他命令处理
                }
            }
        }
    }
    free(data);
    vTaskDelete(NULL);
}

esp_err_t wifi_init(QueueHandle_t cmd_queue)
{
    // 初始化NVS Flash
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        return ret;
    }

    // 初始化网络接口层
    ESP_ERROR_CHECK(esp_netif_init());

    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    // 注册事件处理器
    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                        &wifi_event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                        &wifi_event_handler, NULL, NULL);

    // 初始化WiFi并配置
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    // 创建命令处理任务，使用 usart_get_queue() 获取 UART 驱动创建的队列
    QueueHandle_t uart_queue = usart_get_queue();
    if (uart_queue != NULL) {
        xTaskCreate(wifi_cmd_task, "wifi_cmd_task", 4096, (void *)uart_queue, 3, NULL);
    }

    return ESP_OK;
}

void wifi_register_status_callback(wifi_connect_status_cb_t callback)
{
    s_status_callback = callback;
}
