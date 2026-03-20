# do_away_esp

`do_away_esp` 是一个基于 `ESP-IDF` 的 `ESP32-S3` 工程。项目通过 `UART1` 接收上位机发送的 Wi-Fi 连接命令，在设备侧完成 STA 模式入网，并将连接结果通过串口回传。

当前代码实现的核心目标很明确：

- 初始化 UART 通信接口
- 初始化 Wi-Fi STA 模式
- 监听串口命令 `connect_<ssid>_<password>`
- 连接成功后回传 IP 地址
- 连接失败后回传 `FAIL`

## 功能概述

设备启动后会完成两类初始化：

1. `USART` 初始化
   - 使用 `UART1`
   - 波特率为 `115200`
   - `TX = GPIO17`
   - `RX = GPIO18`

2. `Wi-Fi` 初始化
   - 初始化 `NVS`
   - 初始化 `esp_netif` 和事件循环
   - 配置为 `Wi-Fi Station` 模式
   - 创建 Wi-Fi 命令处理任务，等待串口命令

当串口收到如下格式的命令时：

```text
connect_<ssid>_<password>
```

设备会解析出 SSID 和密码，调用 `esp_wifi_set_config()` 和 `esp_wifi_connect()` 发起联网。连接结果通过 `UART1` 回传：

- 成功：返回 `IP地址 + 换行`
- 失败：返回 `FAIL`

## 代码结构

```text
.
|-- APP/
|   |-- wifi.c        # Wi-Fi 初始化、事件处理、串口命令解析
|   |-- wifi.h
|   |-- usart.c       # UART1 初始化与数据发送
|   |-- usart.h
|   `-- CMakeLists.txt
|-- main/
|   |-- main.c        # 应用入口，串口/Wi-Fi 启动
|   `-- CMakeLists.txt
|-- CMakeLists.txt    # 工程级 CMake，注册 APP 组件目录
`-- sdkconfig         # 当前工程配置
```

各模块职责如下：

- `main/main.c`
  - 创建串口事件队列
  - 初始化 `USART`
  - 初始化 `Wi-Fi`
  - 输出系统 ready 日志

- `APP/usart.c`
  - 配置 `UART1`
  - 安装 UART 驱动
  - 提供串口发送接口
  - 暴露 UART 事件队列句柄

- `APP/wifi.c`
  - 初始化 NVS、网络接口和 Wi-Fi 驱动
  - 注册 Wi-Fi 和 IP 事件回调
  - 创建 Wi-Fi 命令处理任务
  - 解析串口命令并执行联网
  - 在联网成功后回传 IP 地址

## 软件与硬件信息

- 目标芯片：`ESP32-S3`
- 构建系统：`CMake + ESP-IDF`
- 当前工程配置目标：`esp32s3`
- 当前本地工作区可见的 ESP-IDF 版本：`v5.1.2`
- 当前 `sdkconfig` 中配置的 Flash 大小：`2MB`

## 构建与烧录

如果本地已经正确安装并导出 `ESP-IDF` 环境，可直接在工程根目录执行：

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p <PORT> flash monitor
```

示例：

```bash
idf.py -p COM7 flash monitor
```

说明：

- 如果 `sdkconfig` 已经是当前有效配置，通常不需要重复设置 target
- `<PORT>` 需要替换为实际串口号
- `monitor` 默认查看的是下载/日志串口

## 串口协议说明

### 命令格式

```text
connect_<ssid>_<password>
```

例如：

```text
connect_MyWiFi_12345678
```

### 返回格式

连接成功时：

```text
192.168.1.100
```

连接失败时：

```text
FAIL
```

## 运行流程

```text
上电启动
  -> main/app_main()
  -> 初始化 UART1
  -> 初始化 Wi-Fi STA
  -> 创建 Wi-Fi 命令任务
  -> 等待串口命令
  -> 收到 connect_<ssid>_<password>
  -> 配置并发起联网
  -> 联网成功后通过串口返回 IP
```

## 注意事项

- 工程里同时存在两类串口角色：
  - `UART0` 通常用于 ESP-IDF 日志输出与 `monitor`
  - `UART1` 用于业务命令收发
- 当前仅实现了 `connect` 命令，其他业务命令尚未扩展
- 命令解析使用下划线 `_` 作为分隔符，因此 `SSID` 或密码中如果本身包含 `_`，当前实现会产生歧义
- 当前实现要求 `SSID` 和密码都不能为空，因此不支持开放网络
- Wi-Fi 配置里设置了 `WIFI_AUTH_WPA2_PSK` 门限，低于该认证等级的热点可能无法连接

## 适用场景

这个工程适合作为以下场景的基础模板：

- 上位机通过串口给 ESP32-S3 下发联网参数
- 无屏设备的简易配网
- 作为后续 MQTT、HTTP、云平台接入前的联网底座
- 用于串口协议与网络初始化联调

## 后续可扩展方向

- 增加更多串口命令，例如断开连接、查询状态、重连
- 为串口协议增加更稳健的分隔格式或 JSON 封装
- 支持保存和恢复 Wi-Fi 参数
- 增加联网超时和重试策略
- 将联网结果上报给上层业务模块而不只是回传串口
