# 蓝牙与 Wi-Fi 饮水管理终端 · Bluetooth and Wi-Fi water terminal

[中文](#中文) · [English](#english)　`2022 / 21.WIFI透传+cJSON+液晶显示 +温度+RTC+RC522+key+蜂鸣器+led+ADC+蓝牙 · K198`

## 中文

随附说明见 [readme.txt](Doc/readme.txt)

用 Reset_task、Normal_task 和 Suspend_task 区分复位、运行与暂停。检查 RC522 输入、HC-05 初始化和 Wi-Fi 上报中 ID、Card_number、Water_yield 的对应关系。此版在本地能找到所引用的编译源文件。

### 工程与硬件

- 目标芯片  `STM32F103ZE`
- 开发工具  Keil MDK-Arm · `WF-ESP8266`
- 工程文件  [iSO-STM32.uvprojx](Project/RVMDK%EF%BC%88uv5%EF%BC%89/iSO-STM32.uvprojx)
- 源码入口  [main.c](User/main.c)
- 相关源码  [bsp\_esp8266.c](User/ESP8266/bsp_esp8266.c) · [bsp\_esp8266\_test.c](User/ESP8266/bsp_esp8266_test.c) · [bsp\_key.c](User/Key/bsp_key.c) · [rc522\_config.c](User/RC522/rc522_config.c) · [rc522\_function.c](User/RC522/rc522_function.c) · [bsp\_adc.c](User/adc/bsp_adc.c) · [cJSON.c](User/cJSON/cJSON.c) · [cJSON\_Utils.c](User/cJSON/cJSON_Utils.c) · [bsp\_dht11.c](User/dht11/bsp_dht11.c)

| 定义位置 | 引脚、外设与速率定义（节选） |
| --- | --- |
| [bsp\_esp8266.h](User/ESP8266/bsp_esp8266.h) | `macESP8266_CH_PD_PORT = GPIOG`, `macESP8266_CH_PD_PIN = GPIO_Pin_13`, `macESP8266_RST_PORT = GPIOG`, `macESP8266_RST_PIN = GPIO_Pin_14`, `macESP8266_USART_BAUD_RATE = 115200`, `macESP8266_USARTx = USART3`, `macESP8266_USART_TX_PORT = GPIOB`, `macESP8266_USART_TX_PIN = GPIO_Pin_10`, `macESP8266_USART_RX_PORT = GPIOB`, `macESP8266_USART_RX_PIN = GPIO_Pin_11` |
| [bsp\_beep.h](User/beep/bsp_beep.h) | `BEEP_GPIO_PORT = GPIOC`, `BEEP_GPIO_PIN = GPIO_Pin_0` |
| [bsp\_dht11.h](User/dht11/bsp_dht11.h) | `DHT11_Dout1_GPIO_PORT = GPIOD`, `DHT11_Dout1_GPIO_PIN = GPIO_Pin_6`, `DHT11_Dout2_GPIO_PORT = GPIOG`, `DHT11_Dout2_GPIO_PIN = GPIO_Pin_0` |
| [bsp\_hc05.h](User/hc05/bsp_hc05.h) | `BLT_USART_BAUD_RATE = 9600`, `BLT_USARTx = USART2`, `BLT_USART_TX_PORT = GPIOA`, `BLT_USART_TX_PIN = GPIO_Pin_2`, `BLT_USART_RX_PORT = GPIOA`, `BLT_USART_RX_PIN = GPIO_Pin_3` |
| [bsp\_led.h](User/led/bsp_led.h) | `LED1_GPIO_PORT = GPIOC`, `LED1_GPIO_PIN = GPIO_Pin_8`, `LED2_GPIO_PORT = GPIOC`, `LED2_GPIO_PIN = GPIO_Pin_9`, `LED3_GPIO_PORT = GPIOC`, `LED3_GPIO_PIN = GPIO_Pin_12`, `LED4_GPIO_PORT = GPIOC`, `LED4_GPIO_PIN = GPIO_Pin_7`, `LED5_GPIO_PORT = GPIOG`, `LED5_GPIO_PIN = GPIO_Pin_10`, `LED6_GPIO_PORT = GPIOF`, `LED6_GPIO_PIN = GPIO_Pin_2` |
| [bsp\_usart.h](User/usart/bsp_usart.h) | `DEBUG_USARTx = USART1`, `DEBUG_USART_BAUDRATE = 115200`, `DEBUG_USART_TX_GPIO_PORT = GPIOA`, `DEBUG_USART_TX_GPIO_PIN = GPIO_Pin_9`, `DEBUG_USART_RX_GPIO_PORT = GPIOA`, `DEBUG_USART_RX_GPIO_PIN = GPIO_Pin_10` |

以上是当前文件中的定义。板上接线和实际启用的通道还取决于目标配置及条件编译。

### 代码导读

- 入口调用节选  `Sys_Init` → `ESP8266_StaTcpinit` → `PcdReset` → `M500PcdConfigISOType` → `Reset_task` → `Normal_task` → `Suspend_task`
- 文件中的其他函数与调用  `IC_test` · `Alarm_task` · `Warn_task` · `Water_task` · `Warm_task` · `ESP8266send_task` · `LED_GPIO_Config` · `ESP8266_Init` · `DHT11_Init` · `Key_GPIO_Config`
- 报文字段或状态字样  `date` · `time` · `year` · `mon` · `mday` · `hour` · `min` · `sec` · `TH` · `state`

### 编译与验证

打开上方工程文件，在 µVision 中核对器件、时钟和头文件搜索路径。选择原目标，执行 `Rebuild all target files`，先查看构建日志。 如需下载，先确认板型、调试器和 Flash 算法与原工程一致。

在仿真或隔离测试环境中检查空闲、测试卡触发、状态恢复三步，比较状态切换与发出的记录，使用虚构标识。

### 版本与限制

- 与 `2022 / 20.WIFI透传+cJSON+液晶显示 +温度+RTC+RC522+key+蜂鸣器+led+ADC` 对照，入口源码中的符号有变化。 本版可见 `Usart_SendString`
- 保留竞赛阶段原目录和厂商驱动。公开前区分题目框架、配套例程与自己的改动。
- 网络参数位于源码或配置文件内。测试前替换为隔离环境参数，公开前逐项检查，避免泄露凭据。
- 本说明来自静态源码检查，未重新编译或烧录。

---

## English

Bundled notes are available in [readme.txt](Doc/readme.txt)

Trace Reset_task, Normal_task and Suspend_task separately. Compare RC522 input and HC-05 initialization with ID, Card_number and Water_yield in Wi-Fi reports. The referenced compilation sources are present locally.

### Project and hardware

- Device  `STM32F103ZE`
- Tools  Keil MDK-Arm · `WF-ESP8266`
- Project file  [iSO-STM32.uvprojx](Project/RVMDK%EF%BC%88uv5%EF%BC%89/iSO-STM32.uvprojx)
- Source entry  [main.c](User/main.c)
- Related files  [bsp\_esp8266.c](User/ESP8266/bsp_esp8266.c) · [bsp\_esp8266\_test.c](User/ESP8266/bsp_esp8266_test.c) · [bsp\_key.c](User/Key/bsp_key.c) · [rc522\_config.c](User/RC522/rc522_config.c) · [rc522\_function.c](User/RC522/rc522_function.c) · [bsp\_adc.c](User/adc/bsp_adc.c) · [cJSON.c](User/cJSON/cJSON.c) · [cJSON\_Utils.c](User/cJSON/cJSON_Utils.c) · [bsp\_dht11.c](User/dht11/bsp_dht11.c)

| Source | Selected pin, peripheral and rate definitions |
| --- | --- |
| [bsp\_esp8266.h](User/ESP8266/bsp_esp8266.h) | `macESP8266_CH_PD_PORT = GPIOG`, `macESP8266_CH_PD_PIN = GPIO_Pin_13`, `macESP8266_RST_PORT = GPIOG`, `macESP8266_RST_PIN = GPIO_Pin_14`, `macESP8266_USART_BAUD_RATE = 115200`, `macESP8266_USARTx = USART3`, `macESP8266_USART_TX_PORT = GPIOB`, `macESP8266_USART_TX_PIN = GPIO_Pin_10`, `macESP8266_USART_RX_PORT = GPIOB`, `macESP8266_USART_RX_PIN = GPIO_Pin_11` |
| [bsp\_beep.h](User/beep/bsp_beep.h) | `BEEP_GPIO_PORT = GPIOC`, `BEEP_GPIO_PIN = GPIO_Pin_0` |
| [bsp\_dht11.h](User/dht11/bsp_dht11.h) | `DHT11_Dout1_GPIO_PORT = GPIOD`, `DHT11_Dout1_GPIO_PIN = GPIO_Pin_6`, `DHT11_Dout2_GPIO_PORT = GPIOG`, `DHT11_Dout2_GPIO_PIN = GPIO_Pin_0` |
| [bsp\_hc05.h](User/hc05/bsp_hc05.h) | `BLT_USART_BAUD_RATE = 9600`, `BLT_USARTx = USART2`, `BLT_USART_TX_PORT = GPIOA`, `BLT_USART_TX_PIN = GPIO_Pin_2`, `BLT_USART_RX_PORT = GPIOA`, `BLT_USART_RX_PIN = GPIO_Pin_3` |
| [bsp\_led.h](User/led/bsp_led.h) | `LED1_GPIO_PORT = GPIOC`, `LED1_GPIO_PIN = GPIO_Pin_8`, `LED2_GPIO_PORT = GPIOC`, `LED2_GPIO_PIN = GPIO_Pin_9`, `LED3_GPIO_PORT = GPIOC`, `LED3_GPIO_PIN = GPIO_Pin_12`, `LED4_GPIO_PORT = GPIOC`, `LED4_GPIO_PIN = GPIO_Pin_7`, `LED5_GPIO_PORT = GPIOG`, `LED5_GPIO_PIN = GPIO_Pin_10`, `LED6_GPIO_PORT = GPIOF`, `LED6_GPIO_PIN = GPIO_Pin_2` |
| [bsp\_usart.h](User/usart/bsp_usart.h) | `DEBUG_USARTx = USART1`, `DEBUG_USART_BAUDRATE = 115200`, `DEBUG_USART_TX_GPIO_PORT = GPIOA`, `DEBUG_USART_TX_GPIO_PIN = GPIO_Pin_9`, `DEBUG_USART_RX_GPIO_PORT = GPIOA`, `DEBUG_USART_RX_GPIO_PIN = GPIO_Pin_10` |

These are source definitions. Confirm board wiring and active channels against the target configuration and conditional compilation.

### Code guide

- Selected calls in source order  `Sys_Init` → `ESP8266_StaTcpinit` → `PcdReset` → `M500PcdConfigISOType` → `Reset_task` → `Normal_task` → `Suspend_task`
- Other functions and calls in this file  `IC_test` · `Alarm_task` · `Warn_task` · `Water_task` · `Warm_task` · `ESP8266send_task` · `LED_GPIO_Config` · `ESP8266_Init` · `DHT11_Init` · `Key_GPIO_Config`
- Message fields or status strings  `date` · `time` · `year` · `mon` · `mday` · `hour` · `min` · `sec` · `TH` · `state`

### Build and verification

Open the linked project in µVision. Check the device, clock and include paths. Select the original target, run `Rebuild all target files` and review the build log. Before downloading, match the board, debug probe and flash algorithm to the project.

Use simulated input or an isolated setup. Compare idle, test-card and recovery states with the resulting records. Use fictitious identifiers.

### Revision notes and limitations

- Compared with `2022 / 20.WIFI透传+cJSON+液晶显示 +温度+RTC+RC522+key+蜂鸣器+led+ADC`, symbols in the entry source differ. Present here: `Usart_SendString`
- This snapshot retains its competition layout and vendor drivers. Identify the supplied framework and your changes before release.
- Network settings appear in source or configuration files. Use an isolated test endpoint and review embedded values before publication.
- Reviewed from source. No fresh build or hardware programming was performed.
