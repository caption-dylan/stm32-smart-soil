# stm32-smart-soil

基于 STM32F407VET6 的土壤湿度监测工程，使用 C 语言、STM32CubeMX、CMake/Ninja 和 ARM GNU Toolchain，适用于 macOS + VS Code 开发环境。

本项目用于学习 STM32 外设寄存器编程：ADC、USART 和 TIM/PWM 由应用代码直接配置寄存器，系统时钟、SysTick 和基础初始化使用 STM32 HAL/CMSIS。

## 1. 当前功能

- ADC1_IN4（PA4）单通道、单次转换，12 位分辨率，480 个 ADC 时钟周期的采样时间。
- 每次连续采样 8 次取平均，单次转换超时 10 ms，每轮采集后延时 500 ms。
- USART1_TX（PA9）以 115200 baud、8N1 输出原始 ADC 数值和按 3.3 V 参考电压估算的模拟电压；ADC 超时时输出错误日志。
- 保留自编写的 SG90 舵机驱动（PA6 / TIM3_CH1，50 Hz PWM），当前主程序中的舵机演示已注释，不会主动驱动舵机。

- 新增 PB0/PB1 双输入 H 桥水泵控制：ADC 原始值大于 2000 停止，小于等于 2000 启动；采集超时停止。详见 [水泵模块接线与验收](docs/pump-control.md)。

当前没有温度采集、相对湿度百分比自动标定、普通继电器驱动、显示屏或网络上传功能。

## 2. 硬件与接线

| 硬件 | 用途 |
| --- | --- |
| STM32F407VET6 开发板 | 主控制器 |
| 土壤湿度测量模块（带 AO/AOUT） | 模拟信号输入 |
| ST-LINK/V2 或兼容 SWD 调试器 | 烧录与调试 |
| 板载 USB 转串口或 3.3 V TTL USB 转串口模块 | 读取日志 |
| 杜邦线、USB 数据线 | 接线与通信 |
| 万用表（建议） | 测量供电及模拟输出电压 |

土壤湿度模块接线（前提是模块支持 3.3 V 供电且 AO 输出满足 ADC 输入电压范围）：

| 模块引脚 | STM32 开发板 |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| AO / AOUT | PA4（ADC1_IN4） |
| DO / DOUT（如有） | 不连接 |

外置 USB 转串口（板载串口已连接 PA9 时可省略）：

| STM32 | USB 转串口 |
| --- | --- |
| PA9（USART1_TX） | RXD |
| GND | GND |

串口只需接收日志，不需要连接转换器 TXD；不要通过串口模块的 5 V 电源引脚给板子重复供电。

SWD 调试器连接 SWDIO（PA13）、SWCLK（PA14）、GND，以及调试器所需的目标参考电压/VTref；NRST 可按调试需要连接。目标板须按自身要求供电，具体接口定义以实际板卡和调试器为准。

**电气安全：** 先核对传感器型号和引脚，确认 AO 最大输出不超过 STM32 的 ADC 允许输入范围（正常测量范围为 VSSA 到 VREF+）。不要将 5 V 模拟信号直接接到 PA4；若模块必须以 5 V 供电，先确认输出范围并进行适当电平匹配。所有信号共地，断电接线，勿将非防水部分浸水。

## 3. macOS 开发环境

准备以下工具并将命令行工具加入 PATH：

- STM32CubeMX（工程配置文件为 `stm32-smart-soil.ioc`）。
- ARM GNU Toolchain（`arm-none-eabi-gcc`、`arm-none-eabi-g++`、`arm-none-eabi-gdb`）。
- CMake 3.22 或以上、Ninja、OpenOCD。
- VS Code，可安装 CMake Tools、C/C++ 与 Cortex-Debug 或 STM32 调试扩展。

例如使用 Homebrew 安装常用构建工具（ARM GNU Toolchain 另外安装）：

```bash
xcode-select --install
brew install cmake ninja open-ocd
cmake --version
ninja --version
arm-none-eabi-gcc --version
arm-none-eabi-g++ --version
arm-none-eabi-gdb --version
openocd --version
```

## 4. 工程结构

```text
stm32-smart-soil/
├── Core/
│   ├── Inc/
│   │   ├── sg90.h
│   │   └── pump.h
│   └── Src/
│       ├── main.c                # ADC、USART、采集循环
│       ├── sg90.c                # 保留的舵机寄存器驱动
│       └── pump.c                # 双输入 H 桥 GPIO 驱动
├── docs/pump-control.md          # 水泵接线与验收
├── Drivers/                      # STM32 HAL / CMSIS
├── cmake/
│   ├── gcc-arm-none-eabi.cmake   # ARM GCC 工具链
│   └── stm32cubemx/CMakeLists.txt
├── CMakeLists.txt
├── CMakePresets.json
├── build-debug.sh               # Debug 编译
├── build-release.sh             # Release 编译
├── flash.sh                     # OpenOCD 烧录及校验
├── STM32F407xx_FLASH.ld
├── startup_stm32f407xx.s
├── stm32-smart-soil.ioc
└── README.md
```

ADC 和 USART 的寄存器实现位于 `main.c` 的 USER CODE 区块，SG90 驱动仍以外设名称命名。CubeMX 的 .ioc 文件目前未配置这些手写外设；重新生成代码前请先提交/备份，检查 USER CODE、CMake 自定义源文件和引脚冲突是否保留。

## 5. 编译

从项目根目录运行：

```bash
git clone https://github.com/caption-dylan/stm32-smart-soil.git
cd stm32-smart-soil
./build-debug.sh
```

脚本会检查 CMake、Ninja 和 ARM GCC/G++，执行现有 CMake preset 的配置与编译；失败时返回非零退出码。也可直接执行 `cmake --preset Debug` 和 `cmake --build --preset Debug`。

Debug 构建产物：

```text
build/Debug/stm32-smart-soil.elf
build/Debug/stm32-smart-soil.map
```

Release 构建：

```bash
./build-release.sh
```

Release 固件位于 `build/Release/stm32-smart-soil.elf`。

如果从旧工程升级，或者移动过本地目录，请重新生成 CMake 缓存，避免旧目标和绝对路径残留：

```bash
rm -rf build/Debug build/Release
cmake --preset Debug
cmake --build --preset Debug
```

VS Code 中选择 Debug CMake preset 和对应 Build preset。仓库忽略 .vscode 目录；若本地已有 launch.json 或 tasks.json，请将固件路径更新为 `build/Debug/stm32-smart-soil.elf`，也可使用 CMake Tools 的当前目标路径 `${command:cmake.launchTargetPath}`。

## 6. 烧录与调试

ST-LINK 接好 SWD，断开水泵及驱动供电后，在项目根目录执行：

```bash
# 先编译，再烧录已有固件；默认 Debug、100 kHz
./build-debug.sh
./flash.sh

# Release
./build-release.sh
./flash.sh Release

# 指定 SWD 频率（kHz）
./flash.sh Debug 1800

# NRST 正确连接后，可选复位下连接
CONNECT_UNDER_RESET=1 ./flash.sh Debug 100
```

烧录脚本检查 ELF 是否存在且非空，默认采用此前连接成功的 100 kHz，在同一次 OpenOCD 会话完成 init、reset halt、恢复指定频率、Flash 写入、校验、reset run 与退出。只烧录选定的已有产物，不自动编译、不执行全片擦除、不自动重试；烧录前请先运行对应编译脚本，避免使用旧固件。脚本以可执行权限提交，亦可用 `sh ./flash.sh Debug`。SWD USB 连接不稳定时请排查硬件，脚本不能保证修复 USB 或 SWD 故障。

如需 GDB 调试，在第一个终端启动：

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "adapter speed 1800"
```

第二个终端启动：

```bash
arm-none-eabi-gdb build/Debug/stm32-smart-soil.elf
```

GDB 中执行：

```text
target extended-remote localhost:3333
monitor reset halt
load
break main
continue
```

若 SWD 无法连接，检查目标供电、共地、SWDIO/SWCLK、调试器权限及 OpenOCD 配置，必要时降低 adapter speed。避免多个调试工具同时占用 ST-LINK。

## 7. 查看串口日志

在 macOS 查看设备：

```bash
ls /dev/cu.*
```

使用实际串口路径（下例仅为占位）：

```bash
screen /dev/cu.usbserial-XXXX 115200
```

串口参数：115200、8 数据位、无校验、1 停止位、无流控。退出 screen 可按 Ctrl+A 后按 K，再确认退出。

也可在仓库外创建独立 Python 虚拟环境，使用 pyserial：

```bash
python3 -m venv ~/.venvs/stm32-smart-soil
source ~/.venvs/stm32-smart-soil/bin/activate
python -m pip install pyserial
python -m serial.tools.miniterm /dev/cu.usbserial-XXXX 115200
```

退出 miniterm：Ctrl+]。不要复用仓库内历史提交的 .venv-serial，它可能包含其他电脑的绝对路径。

预期日志示例（实际数值取决于传感器及环境）：

```text
BOOT: USART1 PA9 OK
soil_raw=3101, aout=2499 mV, pump=OFF
soil_raw=1406, aout=1133 mV, pump=ON
```

ADC 转换超时时会输出 `soil ADC timeout, pump=OFF`。若打开串口时已经启动，可按开发板复位键重新查看启动日志。

## 8. 土壤湿度标定

当前固件输出 0–4095 的 ADC 原始值和估算电压：

```text
aout_mV = raw × 3300 / 4095
```

3300 mV 是代码假定的参考电压，并非校准后的精密测量结果。

1. 在干燥土壤中记录多次稳定读数并取平均，作为 dry_raw。
2. 在充分湿润的土壤中按传感器允许的插入范围记录稳定读数，作为 wet_raw。
3. 后续可按下式计算相对湿度，要求 dry_raw 与 wet_raw 不相等，再将结果限制在 0–100%。

```text
relative_moisture = 100 × (raw - dry_raw) / (wet_raw - dry_raw)
```

该公式同时支持湿度升高时 ADC 值增大或减小的模块。目前公式仅作为标定说明，未写入固件；相对湿度也不等于科学意义上的体积含水率。

## 9. 常见问题

| 问题 | 排查方法 |
| --- | --- |
| 找不到 ARM 编译器 | 检查 ARM GNU Toolchain 是否安装并加入 PATH |
| 找不到 ELF 或仍使用旧路径 | 清理对应 build 缓存，重新配置；检查本地调试配置 |
| 找不到串口或端口 busy | 检查 USB 数据线及设备路径，退出其他串口工具；可用 lsof 查看占用 |
| 无串口输出 | 确认固件已烧录并运行、PA9 接 RXD、GND 共地、波特率 115200 |
| ADC 一直为 0 或接近 4095 | 检查 PA4、AO/DO 区分、供电、共地和模拟输入电压 |
| ADC 数据波动大 | 检查供电、接线、传感器稳定时间，进行干湿标定 |
| CubeMX 重新生成后行为异常 | 检查 USER CODE、手写驱动与新生成代码是否冲突 |

## 10. 后续开发方向

- 将土壤 ADC 采集和串口模块从 main.c 拆分为独立驱动。
- 添加干湿两点标定、相对湿度输出和传感器异常检测。
- 确认温度传感器后扩展温度采集，并完善缺水、运行超时等保护，再用于自动浇水。

以上后续功能尚未实现；当前工程以土壤湿度采集、串口监测及基础水泵阈值控制为主。
