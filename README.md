# 虚拟示波器 + 信号发生器（STM32 + STC + PCF8591）

> 一个“能跑起来、便于二次开发”的小型软硬件实验工程：  
> - **信号发生器（51DA部分）**：STC15F2K60S2 通过 I2C 控制 **PCF8591** 输出正弦/三角/方波。  
> - **虚拟示波器采集端（32AD部分）**：STM32F103C8 通过 ADC 采样（含滑动均值滤波），经 UART 输出数据到 PC，用任意串口绘图工具即可显示波形。

---

## 目录

- [项目结构](#项目结构)
- [功能概览](#功能概览)
- [硬件与接线](#硬件与接线)
  - [32AD（STM32F103C8）端口定义](#32adstm32f103c8端口定义)
  - [51DA（STC15F2K60S2）端口定义](#51dastc15f2k60s2端口定义)
  - [电气注意事项（重要）](#电气注意事项重要)
- [串口数据与控制协议](#串口数据与控制协议)
  - [STM32 → PC：采样数据流](#stm32--pc采样数据流)
  - [STM32 ← PC：简单命令](#stm32--pc简单命令)
  - [STC ← PC：信号发生器控制命令](#stc--pc信号发生器控制命令)
- [快速开始](#快速开始)
  - [编译/下载：32AD（Keil MDK-ARM）](#编译下载32adkeil-mdk-arm)
  - [编译/下载：51DA（Keil C51 / STC-ISP）](#编译下载51dakeil-c51--stc-isp)
  - [PC 端显示波形](#pc-端显示波形)
- [参数与实现说明](#参数与实现说明)
- [FAQ](#faq)
- [开源与贡献](#开源与贡献)

---

## 项目结构

```
.
├─ 32AD部分/                 # STM32F103C8：ADC采样 + OLED显示 + UART输出
│  ├─ Project.uvprojx        # Keil MDK-ARM 工程
│  ├─ Hardware/              # OLED/ADC/UART/调度器/环形缓冲区/按键/LED
│  ├─ System/                # Delay 等
│  ├─ User/                  # main、SysTick、异常/中断
│  └─ components/ebtn/        # ebtn 按键事件库（消抖、连击、长按等）
└─ 51DA部分/                 # STC15F2K60S2：I2C控制PCF8591输出波形 + UART参数控制
   ├─ prj/demo_micu.uvproj   # Keil C51 工程
   └─ src/
      ├─ driver/             # iic(PCF8591)/Da/uart/key/init 等
      └─ user/main.c
```

> 说明：仓库里包含了一些 Keil 生成的 `Objects/`、`Listings/` 等目录。开源到 GitHub 时建议添加 `.gitignore` 排除构建产物（见文末建议）。

---

## 功能概览

### 32AD（STM32 采集端）

- **ADC1_CH0（PA0）连续采样**，在任务中读取最新值。
- **滑动窗口均值滤波**（窗口大小 `18`），降低噪声。
- **串口输出采样值**（USART1，115200，ASCII 十进制 + `\\r\\n`）。
- **OLED（I2C 软件模拟）显示**：系统 tick、收到的 UART 文本、滤波后的 ADC 数值。
- **简单协作式调度器**：按周期调用 `Adc_Proc()`、`Uart_Send_Proc()`、`Key_Proc()` 等。
- **按键事件库 ebtn**：支持消抖/连击/长按（当前示例在按下 KEY1 时切换 LED）。

### 51DA（STC + PCF8591 信号发生器）

- 通过 I2C 控制 **PCF8591 的 DA 输出**（0~255 对应模拟输出电压）。
- 生成 3 种波形：**正弦 / 三角 / 方波**（通过 `Da_Mode` 切换）。
- 可调参数：
  - `Da_Mode`：波形类型（0/1/2）
  - `Da_Period`：DA 更新周期（ms，8~40）
  - `Da_Max`：幅度百分比（30~100）
- 支持 **串口命令**调整参数，并通过按键矩阵实现本地调参。

---

## 硬件与接线

你可以按“最小可运行”来搭建：

- 1× STM32F103C8（常见 BluePill 亦可）
- 1× 0.96" I2C OLED（SSD1306 常见款）
- 1× USB-TTL 串口（3.3V 电平，连接 STM32 的 USART1）
- 1× STC15F2K60S2 开发板（或最小系统）
- 1× PCF8591 模块（I2C AD/DA）
- 若想“自激自测”：把 **PCF8591 的 DA 输出**接到 **STM32 的 ADC 输入**（务必注意电压范围）

### 32AD（STM32F103C8）端口定义

以代码为准（见 `32AD部分/Hardware/*.c`）：

- **ADC 输入**
  - `PA0`：ADC1 Channel 0（`AD_Init()`）
- **串口（USART1，115200 8N1）**
  - `PA9`：TX
  - `PA10`：RX（`USART1_Init()` + RXNE 中断 + 超时成帧）
- **OLED（I2C 软件模拟）**
  - `PB8`：SCL
  - `PB9`：SDA
  - I2C 地址：写地址 `0x78`（对应 7-bit 地址 `0x3C`）
- **LED**
  - `PA1`：LED1（低电平点亮，`LED1_Turn()`）
- **按键**
  - 代码中 KEY1 读取为 `PA2`
  - 代码中 KEY2 读取为 `PB1`（当前 `Key_Init()` 未初始化 PB1，如需启用可自行补充 GPIOB 时钟与 PB1 输入配置）

### 51DA（STC15F2K60S2）端口定义

以代码为准（见 `51DA部分/src/driver/*.c`）：

- **I2C（软件模拟）**
  - `P2.0`：SCL（`sbit scl = P2^0;`）
  - `P2.1`：SDA（`sbit sda = P2^1;`）
  - PCF8591 I2C 地址：`0x90`（写），`0x91`（读）
  - DA 使能/控制字：`0x41`（见 `Da_Write()`）
- **串口**
  - `Uart1_Init()` 配置为 **9600bps@12MHz**（代码注释与定时器参数以 12MHz 为前提）
  - STC 的 UART 引脚随芯片/配置而定，常见默认是 `P3.0(RXD)` / `P3.1(TXD)`（请以你的板子为准）
- **按键矩阵扫描**
  - 行：`P4.4`、`P4.2`、`P3.5`、`P3.4`
  - 列：`P3.3`、`P3.2`、`P3.1`、`P3.0`
  - 本工程使用的按键码主要在 `4~8`（切波形、调周期、调幅度）

### 电气注意事项（重要）

- **STM32F103 的 ADC 输入范围通常是 0~3.3V**（与 Vref+ 相关）。  
  **如果你的 PCF8591/信号发生器是 5V 供电，DA 输出可能接近 5V**，直接接到 `PA0` 可能损坏 STM32。
  - 推荐方案 A：让 PCF8591 也使用 **3.3V 供电**（确保模块支持 3.3V）。
  - 推荐方案 B：在 DA 输出与 `PA0` 之间加 **分压/限幅**（例如电阻分压 + TVS/钳位）。
- 两块板子互连时务必 **共地（GND 连接）**。
- 串口连接请确认 **电平一致**（STM32 侧建议 3.3V TTL）。

---

## 串口数据与控制协议

### STM32 → PC：采样数据流

默认由 `Uart_Send_Proc()` 周期性发送（见 `32AD部分/Hardware/myuart.c`）：

- 波特率：**115200**
- 数据格式：**ASCII 十进制数字** + `\\r\\n`
- 含义：当前滤波后的 ADC 值（12-bit ADC 时典型范围 0~4095）

示例（PC 端收到的文本）：

```
1234
1235
1234
...
```

电压换算（以 3.3V 参考为例）：

```
V ≈ adc_value / 4095 * 3.3
```

### STM32 ← PC：简单命令

STM32 侧对“串口空闲超过 10ms”的数据视作一帧字符串（见 `uart_task()`）。

当前内置示例命令：

- `led on`：切换 LED（`LED1_Turn()`）

> 你可以在 `uart_task()` 里继续扩展命令解析，例如：设置发送频率、滤波窗口大小、触发模式等。

### STC ← PC：信号发生器控制命令

STC 侧同样使用“串口空闲超时”进行成帧（`Uart_Proc()` 中以 `Uart_Recv_Tick>=10` 判定，Timer0 每 1ms 递增）。

可用命令（区分大小写）：

- `Da_Mode:X`
  - `X=0`：正弦波
  - `X=1`：三角波
  - `X=2`：方波
- `Da_Period:N`
  - `N`：DA 更新周期（8~40，单位 ms）
- `Da_Max:N`
  - `N`：幅度百分比（30~100）

返回值：STC 会通过 `printf()` 输出 `ok` / `too high` / `too low` 等提示文本。

---

## 快速开始

### 编译/下载：32AD（Keil MDK-ARM）

1. 使用 Keil uVision5 打开：`32AD部分/Project.uvprojx`
2. 目标芯片：`STM32F103C8`（工程内已配置）
3. 编译（Build）
4. 使用 ST-Link 通过 SWD 下载到板子
5. 连接硬件：
   - OLED：`PB8/PB9` + 3.3V + GND
   - USB-TTL：`PA9(TX)` → RX，`PA10(RX)` ← TX，GND
   - 被测信号：接入 `PA0`（确认电压范围！）

### 编译/下载：51DA（Keil C51 / STC-ISP）

1. 使用 Keil C51 打开：`51DA部分/prj/demo_micu.uvproj`
2. 编译后会生成：`51DA部分/prj/Objects/demo_micu.hex`
3. 使用 STC 官方下载工具（如 STC-ISP）通过串口烧录到 STC15F2K60S2
4. 连接硬件：
   - PCF8591：`P2.0(SCL)` / `P2.1(SDA)` + VCC + GND

### PC 端显示波形

仓库目前**不包含专用上位机**，你可以用任意支持“按行读取串口数据”的工具：

- 方案 A：串口绘图工具（推荐）
  - 例如 SerialPlot / VOFA+ 等（设置 115200，换行分隔）
- 方案 B：Python 快速画图（示例思路）
  - 使用 `pyserial` 读取每行数字，再用 `matplotlib` 画曲线（你也可以做触发、FFT、保存 CSV 等扩展）

---

## 参数与实现说明

### 32AD（STM32）采样/发送节奏

- `Adc_Proc()` 周期：`2ms`
- `Uart_Send_Proc()` 周期：`2ms`
- 滤波窗口：`18` 点滑动均值  
  - 由于每 2ms 取一次样，窗口覆盖约 `18 * 2ms = 36ms`

> 当前实现“读取 DMA 最新值 + 任务中处理”，属于易理解版本。  
> 如果你希望更高采样率/更稳定时基，可改为“定时器触发 ADC + DMA 双缓冲 + 半满/满中断”。

### 51DA（STC）波形频率估算

波形查表（或计算）按 `180` 个点循环输出，点更新周期为 `Da_Period(ms)`，则：

```
f ≈ 1000 / (180 * Da_Period)
```

例如：

- `Da_Period=20ms` → `f≈0.277Hz`
- `Da_Period=8ms`  → `f≈0.694Hz`

> 如果你希望生成更高频率波形，需要把“调度 tick”从 1ms 提升到更高分辨率，或用更合适的定时器输出方式。

---

## FAQ

1. **PC 端没有波形/没有数据**
   - 确认串口号与波特率：STM32 为 **115200**
   - 确认共地、TX/RX 没接反
   - 确认 STM32 程序已运行（OLED 是否点亮/是否有数值变化）

2. **OLED 不亮**
   - 检查 `PB8/PB9` 接线、供电、GND
   - 某些模块 I2C 地址可能不同（本工程使用 `0x3C` 对应 `0x78` 写地址）
   - 如果你的 OLED 模块没有上拉电阻，需要外接上拉（一般模块自带）

3. **ADC 数值异常（一直满量程/一直为 0）**
   - 检查 `PA0` 是否悬空/是否超量程
   - 检查信号源幅度是否超过 3.3V（避免损坏）

---

## 开源与贡献

### 建议的开源补充

为了更适合发布到 GitHub，本仓库已补齐/建议补齐：

- `LICENSE`：已提供（MIT）
- `.gitignore`：已提供（过滤 Keil 输出目录，如 `Objects/`、`Listings/`、`*.uvoptx` 等）
- `docs/`：建议你后续补上接线图、实物图、波形截图、原理图/PCB（如果有）

### 贡献方式

欢迎通过 Issue / PR：

- 修复硬件初始化细节（例如 STM32 端 KEY2 的 PB1 初始化）
- 提升采样/输出性能（ADC 触发、DMA 双缓冲、二进制协议）
- 增加 PC 端上位机（Python/Qt/C#/WebSerial 均可）

---

## License

本项目采用 **MIT License**，详见 `LICENSE`。

---

## 致谢

- STMicroelectronics STM32F1 标准外设库（StdPeriph）
- `ebtn` 按键事件处理库（已作为源码集成在 `32AD部分/components/ebtn/`）
