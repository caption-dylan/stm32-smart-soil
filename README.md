# ESP32-C3 土壤湿度监测：入门开发说明

> 版本：v1.0 · 2026-12-01  
> 开发环境：macOS + VS Code + ESP-IDF（C 语言）  
> 项目范围：**仅土壤湿度测量，不涉及温度、LED、水泵、继电器、OLED 或云平台。**

## 1. 项目目标

使用 ESP32-C3 读取土壤湿度传感器模块的模拟信号，通过 ADC 采样，并在 Mac 串口输出原始数值和经过标定的相对湿度百分比。学习目标是自己封装 `soil_moisture.c/.h`，**不引用第三方土壤湿度设备库**。芯片内部 ADC 控制器使用 ESP-IDF 官方驱动。

第一阶段的完成标准：

1. ESP32-C3 能正常烧录、运行并打印串口日志。
2. 传感器在干燥、湿润环境中，ADC 读数有可重复的变化。
3. 能记录干/湿两个基准值并输出 0–100% 的**相对湿度指标**。
4. 能区分“设备连接错误/ADC 读取失败”与“湿度变化”，不把未经标定的 ADC 原始值当成真实土壤含水率。

## 2. 当前已有硬件与需要确认的信息

**已知：目前仅有「土壤测量模块」，没有温度传感器。** ESP32-C3 开发板及其他配件是否已有，需要按实际情况准备。

首先观察模块上的丝印和针脚：

| 模块针脚/标识 | 常见含义 | 第一阶段处理 |
|---|---|---|
| `VCC` / `+` | 供电正极 | 查看模块支持的供电范围，优先考虑 3.3V |
| `GND` / `-` | 地 | 与 ESP32-C3 共地 |
| `AO` / `AOUT` | 模拟电压输出 | **推荐接 ADC 读取** |
| `DO` / `DOUT` | 比较器数字输出（部分模块才有） | 暂不连接；只能判断阈值，不代表连续湿度值 |

有些土壤模块是电阻式双叉探针，有些是电容式长条探针，两者工作原理、供电要求、输出方向不同。**必须先确认模块型号、针脚和 AO 最大输出电压。** 如果只有 `DO` 而没有 `AO`，本文的 ADC 程序不适用，需要改为 GPIO 数字输入。

> **安全重点**：ESP32-C3 的 GPIO 不是 5V 容忍输入。不要把可能高于 3.3V 的 AO/DO 输出直接接到 ESP32-C3。不能根据线色猜测针脚，也不要在带电状态插拔接线。

## 3. 采购清单（只买缺少的）

| 物品 | 数量 | 用途 |
|---|---:|---|
| ESP32-C3-DevKitM-1 开发板 | 1 | 主控制器；若已有则不用买 |
| 现有土壤湿度测量模块 | 1 | 需要能输出 `AO/AOUT`，无需再买传感器 |
| 面包板 + 杜邦线 | 1 套 | 接线，按探头实际接口选公对母/公对公 |
| USB 数据线 | 1 | Mac 连接、固件烧录；需支持数据传输 |
| 数字万用表 | 1（建议） | 检查电源和 AO 输出是否超过安全范围 |

第一阶段**不采购** DS18B20、OLED、继电器、水泵、温度模块等。

## 4. 接线（仅限已确认支持 3.3V 供电与安全模拟输出的 AO 模块）

以下以 **ESP32-C3-DevKitM-1 + 具有 VCC/GND/AO 的模块**为例：

| 土壤湿度模块 | ESP32-C3 开发板 |
|---|---|
| `VCC` | `3V3`（仅当模块规格支持） |
| `GND` | `GND` |
| `AO` / `AOUT` | `GPIO0`（ADC1 通道 0） |
| `DO` / `DOUT` | 不连接 |

ESP32-C3 的 GPIO0 对应 `ADC1_CH0`；此处使用 ADC1 而不是 GPIO 数字采样。不要把不同 ESP32 开发板的排针编号当成通用引脚图。

**电压检查**：先只给传感器接电源和地，使用万用表确认 AO 在可能工况下不会超过 ESP32-C3 的输入允许范围；模拟测量的有效量程也受 ADC 衰减档位和芯片规格限制。超过范围必须先做适当的电平匹配/分压设计，不要直接连接。

## 5. Mac 开发环境

1. 安装 Xcode Command Line Tools：

   ```bash
   xcode-select --install
   ```

2. 安装 VS Code 和 Espressif 官方 **ESP-IDF 扩展**。
3. 使用 ESP-IDF Installation Manager（EIM）安装受支持的 ESP-IDF 稳定版本与 ESP32-C3 工具链；通过 EIM 打开的 IDF Terminal 验证：

   ```bash
   idf.py --version
   ```

4. 确保 USB 数据线和开发板可以被 Mac 识别：

   ```bash
   ls /dev/cu.*
   ```

官方资料：
- ESP32-C3 入门：<https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/get-started/>
- ESP32-C3 ADC 单次采样：<https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/adc/adc_oneshot.html>
- 官方 ADC 示例：<https://github.com/espressif/esp-idf/tree/master/examples/peripherals/adc/oneshot_read>

## 6. 第一个工程目录

```text
esp32-soil-moisture/
├── CMakeLists.txt
└── main/
    ├── CMakeLists.txt
    ├── main.c
    ├── soil_moisture.h
    └── soil_moisture.c
```

### 6.1 根目录 `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32_soil_moisture)
```

### 6.2 `main/CMakeLists.txt`

```cmake
idf_component_register(
    SRCS "main.c" "soil_moisture.c"
    INCLUDE_DIRS "."
    REQUIRES esp_adc
)
```

### 6.3 `main/soil_moisture.h`

```c
#ifndef SOIL_MOISTURE_H
#define SOIL_MOISTURE_H

#include "esp_err.h"

// 初始化 ESP32-C3 ADC1_CH0 (GPIO0)
esp_err_t soil_moisture_init(void);

// 读取多个样本的平均值，输出 12-bit ADC 原始读数
esp_err_t soil_moisture_read_raw(int *raw);

// 使用实测的干/湿参考点计算相对湿度百分比
// 未进行标定之前，不可把结果当作真实体积含水率
float soil_moisture_relative_percent(int raw, int dry_raw, int wet_raw);

#endif
```

### 6.4 `main/soil_moisture.c`

```c
#include "soil_moisture.h"

#include <stdlib.h>
#include "esp_adc/adc_oneshot.h"

#define SOIL_ADC_UNIT    ADC_UNIT_1
#define SOIL_ADC_CHANNEL ADC_CHANNEL_0  // ESP32-C3 GPIO0
#define SAMPLE_COUNT    16

static adc_oneshot_unit_handle_t adc_handle = NULL;

esp_err_t soil_moisture_init(void)
{
    if (adc_handle != NULL) {
        return ESP_OK;
    }

    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = SOIL_ADC_UNIT,
    };

    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &adc_handle);
    if (err != ESP_OK) return err;

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };

    err = adc_oneshot_config_channel(
        adc_handle, SOIL_ADC_CHANNEL, &chan_cfg);
    if (err != ESP_OK) {
        adc_oneshot_del_unit(adc_handle);
        adc_handle = NULL;
    }
    return err;
}

esp_err_t soil_moisture_read_raw(int *raw)
{
    if (raw == NULL || adc_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    int sum = 0;
    for (int i = 0; i < SAMPLE_COUNT; ++i) {
        int value = 0;
        esp_err_t err = adc_oneshot_read(
            adc_handle, SOIL_ADC_CHANNEL, &value);
        if (err != ESP_OK) return err;
        sum += value;
    }

    *raw = sum / SAMPLE_COUNT;
    return ESP_OK;
}

float soil_moisture_relative_percent(int raw, int dry_raw, int wet_raw)
{
    if (dry_raw == wet_raw) return -1.0f;

    // 同时支持「越湿数值越小」和「越湿数值越大」的模块
    float percent = 100.0f * (raw - dry_raw) /
                    (float)(wet_raw - dry_raw);

    if (percent < 0.0f) percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;
    return percent;
}
```

> 这里 `ADC_ATTEN_DB_12` 代表 ADC 衰减设置，**不表示可以输入 12V**。本示例只读取原始 ADC 数据，不声称其可以直接精确换算为 mV。ESP-IDF 的 ADC 校准接口可用于后续测量电压。

### 6.5 `main/main.c`

```c
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soil_moisture.h"

static const char *TAG = "SOIL";

// 实测后替换下面两个数；初始阶段先只观察 ADC raw。
#define DRY_RAW  -1
#define WET_RAW  -1

void app_main(void)
{
    ESP_ERROR_CHECK(soil_moisture_init());
    ESP_LOGI(TAG, "Soil moisture sampling started");

    while (1) {
        int raw = 0;
        esp_err_t err = soil_moisture_read_raw(&raw);

        if (err != ESP_OK) {
            ESP_LOGE(TAG, "ADC read failed: %s", esp_err_to_name(err));
        } else if (DRY_RAW >= 0 && WET_RAW >= 0 && DRY_RAW != WET_RAW) {
            float percent = soil_moisture_relative_percent(
                raw, DRY_RAW, WET_RAW);
            ESP_LOGI(TAG, "raw=%d, relative_moisture=%.1f%%", raw, percent);
        } else {
            ESP_LOGI(TAG, "raw=%d (not calibrated)", raw);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
```

> 注意：上述程序要求所选 ESP-IDF 版本包含 `esp_adc` 组件和 ADC oneshot API。代码按 ESP-IDF 5.x/6.x 现代接口组织，具体安装版本请以其对应文档为准。

## 7. 编译、烧录和查看日志

在 EIM 的 IDF Terminal 中进入项目目录：

```bash
idf.py set-target esp32c3
idf.py build
ls /dev/cu.*
# 用真实串口路径替换下面的示例
idf.py -p /dev/cu.usbmodemXXXX flash monitor
```

正常运行时可看到类似输出（数字仅为示例）：

```text
I (1200) SOIL: Soil moisture sampling started
I (3200) SOIL: raw=3021 (not calibrated)
I (5200) SOIL: raw=2855 (not calibrated)
```

串口监视器一般可使用 `Ctrl+]` 退出。

## 8. 干湿两点标定

1. 先确认模块和接线正常，在干燥环境记录连续 10–20 次稳定读数，求平均作为 `DRY_RAW`。
2. 再将探头按其防水范围放入**充分湿润的土壤**，记录稳定平均值作为 `WET_RAW`。不要将未防水的电路板部分浸入水中。
3. 将两个值填入 `main.c` 的 `DRY_RAW`、`WET_RAW`，重新编译烧录。
4. `relative_moisture` 越接近 0%，表示越接近你记录的“干燥基准”；越接近 100%，表示越接近“湿润基准”。

**重要**：这只是传感器的相对湿度指标，不是经过土壤类型、盐度、温度等因素校准后的科学意义上的体积含水率。不同土壤类型和传感器型号应分别标定。若干湿读数非常接近，先排查供电、模块输出和接线。

## 9. 常见问题

| 现象 | 首先检查 |
|---|---|
| 串口不存在 | USB 线是否支持数据、开发板驱动、端口变化、是否需要下载模式 |
| `raw` 一直是 0 | AO 是否接错、GND 是否共地、模块是否供电、模块是否仅有 DO |
| `raw` 长期接近满量程 | AO 电压是否超过 ADC 当前可测范围；立即检查输入电压安全性 |
| 干湿变化方向相反 | 不必强制写死方向；两点标定算法已兼容 |
| 数值上下跳动 | 电源噪声、接线松动、传感器本身稳定时间；可做多次平均和移动平均 |
| 仅能检测干/湿、没有连续数据 | 模块可能仅输出 DO，或拿错了 AO/DO |

## 10. 学习顺序与验收

- **第 1 步**：会读传感器丝印，理解 VCC、GND、AO、DO，确认模块供电/输出电压。
- **第 2 步**：在 Mac 安装 ESP-IDF，编译最简工程，成功烧录。
- **第 3 步**：连接 AO 到 GPIO0，通过 ADC 打印原始数值。
- **第 4 步**：在干燥和湿润土壤中重复实验，得到不同的稳定读数。
- **第 5 步**：封装 `.h/.c`、进行干湿标定、输出相对湿度百分比。
- **第 6 步**：学习 ADC 采样、平均滤波、异常处理和传感器工作原理。

**当前不做**：温度采集、自动浇水、继电器控制、OLED 显示、Wi-Fi 上传、数据库与 Java 后端。先把单个土壤湿度测量模块驱动写好并验证。

## 11. 下一步需确认的唯一硬件细节

请查看现有土壤测量模块的型号或针脚照片：究竟是 `VCC/GND/AO/DO` 四针、`VCC/GND/AO` 三针，还是其他类型？这会决定是否能直接使用本说明中的 ADC 方案；**未确认前不要直接照表上电接线。**
