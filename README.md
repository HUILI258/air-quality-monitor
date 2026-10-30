# STM32F103 室内空气质量监测终端

基于 **STM32F103C8T6 + HAL 库 + FreeRTOS** 的室内环境监测系统，采集 **CO₂、温湿度、光照、噪声、距离**，OLED 实时显示，阈值超标时声光报警，并计算**综合环境指数（AQI）**。

> 本项目由 [EnvMonitor](https://github.com/kennySzhucheng/EnvMonitor) 骨架扩展而来，新增 SCD30（CO₂）、MAX9814（噪声）、HC-SR04（距离）驱动与综合指数计算。详见 [ATTRIBUTION.md](ATTRIBUTION.md)。

---

## 当前适配硬件

本仓库当前代码对应下面这套实际器件；`DHT22`、`ESP8266` 为可选模块，默认关闭。

| 器件 | 型号/说明 | 接口 |
|---|---|---|
| 主控 | STM32F103C8T6（Blue Pill） | 3.3 V 逻辑，64 KB Flash / 20 KB RAM |
| CO₂/温湿度 | SCD30 **6 针模块** | I²C 0x61，VIN 5 V |
| 光照 | BH1750（GY-302） | I²C 0x23，ADDR 接地 |
| 显示 | OLED SSD1306 **4 针** | I²C 0x3C，VCC 3.3 V |
| 噪声 | MAX9814 | 模拟输出 → PA1（ADC1_IN1） |
| 距离 | HC-SR04 | 5 V 供电，Trig=PB0，Echo 分压→PB1 |
| 蜂鸣器 | **高电平触发**有源蜂鸣器模块 | I/O → PB15 |
| 指示 | 红/黄/绿 LED | PB12/PB13/PB14，各串 330 Ω |
| 输入 | 3 个按键 | PA4/PA5/PA6 → GND |
| 烧录/调试 | ST-Link | SWDIO=PA13，SWCLK=PA14，GND |

### 与早期版本的差异

- **SCD30 改为 6 针模块**：`VIN/GND/SDA/SCL/RDY/3Vo`，只接 4 根；`RDY`、`3Vo` 空着，没有 `SEL`。
- **蜂鸣器改为高电平触发**：PB15 高=响，低=关；上电初始低。
- **HC-SR04 已启用**：开机显示 `DIST ON`；绿色 LED 在 <20 cm 时亮。
- **DHT22 / ESP8266 未接**：`HW_ENABLE_DHT22=0`；ESP8266 上云仍为可选。
- **新增 I²C 上电自检**：显示 `61:Y 23:Y 3C:Y`，便于接线排查。
- **新增距离显示**：详情页（2/5）显示 `Dist`。
- **ADC 时钟修正**：`Noise_Init()` 补 `RCC_ADCPCLK2_DIV6`，ADC 12 MHz。
- **FreeRTOS 堆调整**：10 KB → 12 KB，避免任务创建时堆不足。

如果使用 7 针裸 SCD30（`VDD/GND/SCL/SDA/RDY/PWM/SEL`），把 `VDD` 接 3.3 V、`SEL` 接 GND；6 针模块不要找 SEL。

---

## 功能

| 模块 | 说明 |
|---|---|
| SCD30 | CO₂ 浓度（ppm）+ 温度 + 湿度，I²C，带 CRC8 校验 |
| BH1750 | 环境光照强度（lux），I²C |
| MAX9814 | 环境噪声，模拟输出 → ADC 采样 → RMS → 相对 dB |
| HC-SR04 | 超声波距离，绿色 LED 做 <20 cm 靠近指示 |
| OLED SSD1306 | 0.96 寸 I²C 屏，5 页菜单：主页/详情/设置/WiFi/关于 |
| 三色 LED | 红=CO₂/AQI/高温；黄=噪声/低湿；绿=有人靠近 |
| 蜂鸣器 | 报警条件上升沿触发，队列异步播放，不阻塞 |
| 综合指数 AQI | CO₂/噪声/温湿度加权，0~100 + 优/良/中/差等级 |
| DHT22（可选） | SCD30 失效时回退提供温湿度，默认关闭 |
| ESP8266（可选） | UART1 上云，默认关闭 |

---

## 硬件接线

### 主接线表

| 外设 | 引脚 | 说明 |
|---|---|---|
| SCD30 | VIN=5V，GND=GND，SCL=PB6，SDA=PB7 | 6 针模块；RDY/3Vo 不接 |
| BH1750 | VCC=3.3V，GND=GND，SCL=PB6，SDA=PB7，ADDR=GND | 地址 0x23 |
| OLED SSD1306 | VCC=3.3V，GND=GND，SCL=PB6，SDA=PB7 | 地址 0x3C |
| MAX9814 | VDD=3.3V，GND=GND，OUT=PA1 | ADC1_IN1；GAIN/AGC 先悬空 |
| HC-SR04 | VCC=5V，GND=GND，TRIG=PB0，ECHO=分压后接 PB1 | Echo 必须 1k/2k 分压 |
| LED 红/黄/绿 | PB12/PB13/PB14 → 330 Ω → LED → GND | 高电平点亮 |
| 蜂鸣器 | VCC=3.3V 或 5V，GND=GND，I/O=PB15 | 高电平触发 |
| 按键 | PA4/PA5/PA6 → 按键 → GND | 内部上拉 |
| ST-Link | SWDIO=PA13，SWCLK=PA14，GND=GND | USB 供电时不接 3.3V / 5V |

> DHT22、ESP8266 当前未接，不在本接线图集内；需要时再按代码说明补接。

### 接线图集

接线图已按模块拆分；完整系统原理图为 PDF。

| 图 | 内容 |
|---|---|
| [00_系统原理图.pdf](docs/images/wiring/00_system_schematic.pdf) | 完整系统原理图，适合打印 |
| [01_电源与主控.png](docs/images/wiring/01_power_main.png) | 5V/3.3V/GND、Blue Pill、ST-Link |
| [02_I2C总线.png](docs/images/wiring/02_i2c_bus.png) | SCD30、BH1750、OLED 共用 PB6/PB7 |
| [03_模拟与距离.png](docs/images/wiring/03_analog_distance.png) | MAX9814、HC-SR04 与 Echo 分压 |
| [04_LED_蜂鸣器_按键.png](docs/images/wiring/04_led_buzzer_keys.png) | LED、蜂鸣器、3 个按键 |

![I2C 总线接法](docs/images/wiring/02_i2c_bus.png)

### 6 针 SCD30

| SCD30 引脚 | 作用 | 接法 |
|---|---|---|
| VIN | 电源输入（3–5 V） | 接 5 V |
| GND | 地 | 接 GND |
| SDA | I²C 数据 | 接 PB7 |
| SCL | I²C 时钟 | 接 PB6 |
| RDY | 数据就绪输出 | 不接 |
| 3Vo | 3.3 V 输出 | 不接（不要当电源输入） |

模块自带 10 kΩ I²C 上拉；如果总线较长或读数不稳，可再给 PB6/PB7 各并一只 4.7 kΩ 到 3.3 V。不要上拉到 5 V。

### HC-SR04 Echo 分压

```text
HC-SR04 ECHO ──[1 kΩ]──┬──> PB1
                       │
                     [2 kΩ]
                       │
                      GND
```

PB1 不是 5 V 容忍脚，Echo 不能直接接 PB1。1 kΩ 在上（Echo→节点），2 kΩ 在下（节点→GND），节点接 PB1。

### 电源

- 3.3 V：BH1750、OLED、MAX9814、LED、按键上拉。
- 5 V：HC-SR04、SCD30 VIN、（按模块）蜂鸣器。
- 所有 GND 共地。
- 推荐 USB 给 Blue Pill 供电；ST-Link 只接 SWDIO/SWCLK/GND。只用 ST-Link 3.3 V 时 5 V 轨没有电，HC-SR04 不能工作。

---

## 软件架构

```text
App/                应用层任务与逻辑
  task_sensor.c     采集任务(5s)：SCD30 + BH1750 + MAX9814 + HC-SR04 + AQI
  task_alarm.c      报警任务(500ms)：阈值判断 + LED + 蜂鸣器(边沿触发)
  task_display.c    显示任务(1s)：OLED 菜单渲染
  task_buzzer.c     蜂鸣器任务：队列驱动
  aqi.c/h           综合环境指数计算
Drivers/
  SCD30/scd30.c     自写 SCD30 驱动（HAL I²C + CRC8）
  Noise/noise.c     MAX9814 噪声驱动（ADC1 + RMS）
  BH1750/ OLED/ Buzzer/ LED/ DHT22/ HC_SR04/ ESP8266 ...
Core/               main.c / main.h / i2c.c / gpio.c
MDK-ARM/            Keil MDK 工程 EnvMonitor.uvprojx
```

并发保护：`I2C_Mutex`（OLED/BH1750/SCD30 共用总线）、`Data_Mutex`（全局数据）、`UART_Mutex`。

---

## 编译与烧录

### 环境

- Keil MDK-ARM（建议 5.24 或更高）
- ARM Compiler 5（AC5）
- Keil.STM32F1xx_DFP 2.2.0
- ST-Link 驱动

### 步骤

1. 打开 `MDK-ARM/EnvMonitor.uvprojx`。
2. `Project → Options for Target → Debug`，选择 **ST-Link Debugger**。
3. `Settings`：`Port=SW`，`Max Clock=1 MHz`。
4. `Flash Download`：勾选 `Reset and Run`；确认有 `STM32F10x Med-density Flash` 算法，没有就 `Add`。
5. 按 `F7` 编译，确认 `0 Error(s), 0 Warning(s)`。
6. 按 `F8` 下载；正常显示 `Programming Done / Verify OK`。
7. 下载完按一下复位。

编译输出在 `MDK-ARM/EnvMonitor/EnvMonitor.hex`。

### 下载失败时

如果 Keil 报：

```text
Internal DLL Error
Error: Flash Download failed - Target DLL has been cancelled
```

依次检查：

1. Blue Pill 是否上电，电源 LED 是否亮。
2. ST-Link `SWDIO` 是否接 PA13、`SWCLK` 是否接 PA14，GND 是否共地。
3. `BOOT0` 是否为 0。
4. 换 USB 口/数据线。
5. `Debug → Settings → Connect under Reset` 再试。
6. 运行 `C:\Keil_v5\ARM\STLink\ST-LinkUpgrade.exe` 升级 ST-Link 固件。

更完整的接线、烧录、测试和故障排查见 [docs/HARDWARE_TEST_FLASH.md](docs/HARDWARE_TEST_FLASH.md)。

---

## 上电自检

复位后 OLED 显示约 2.5 秒：

```text
Air Quality v1.1

I2C
61:Y 23:Y 3C:Y
DIST ON
```

| 显示 | 含义 |
|---|---|
| 61:Y | SCD30 应答 |
| 23:Y | BH1750 应答 |
| 3C:Y | OLED 应答 |
| DIST ON | HC-SR04 已启用 |
| 任一 `-` | 对应模块没认到，先查该模块 |

如果 `61:-`，先查 SCD30 的 `VIN=5V`、`GND`、`SDA→PB7`、`SCL→PB6`；`RDY/3Vo` 空着，6 针模块没有 `SEL`。

---

## 测试步骤

### 主页面

```text
=== AIR QUALITY ===
CO2:  xxx ppm
T:xx.xxC H:xx.x%
Lux:xxxxx dB:xx
AQI:xx Good
WiFi:--      [1/5]
```

首轮采样前显示 `--` 是正常的；上电 5–10 秒后出第一组数据。距离不在主页面，按 KEY1 翻到详情页（2/5）看 `Dist`。

### 逐项测试

| 测试 | 操作 | 预期 |
|---|---|---|
| I²C 自检 | 看开机 61/23/3C | 三个都是 Y |
| CO₂ | 对 SCD30 轻轻呼气 3–5 秒 | CO₂ 上升；>1000 ppm 红灯亮、蜂鸣器三声 |
| 温湿度 | 看 T/H | 接近室温/环境湿度 |
| 光照 | 遮住 BH1750，再用手机灯照 | Lux 明显变小/变大 |
| 噪声 | 安静时看 dB；拍手/说话 | dB 上升；>55 黄灯亮、蜂鸣器两声 |
| 距离 | 手掌离 HC-SR04 约 10 cm，按 KEY1 看 Dist | Dist 约 10 cm |
| 绿灯 | 手掌靠近 <20 cm | 绿灯亮、蜂鸣器一声 |
| 红灯 | CO₂>1000 或 AQI>75 或温度>30 | 红灯亮 |
| 黄灯 | 噪声>55 或湿度<30% | 黄灯亮 |
| 按键 | 按 KEY1/KEY3 | 页面循环/回主页 |
| 稳定性 | 连续运行 10 分钟 | 不死机、不复位 |

### 报警阈值

| 条件 | 阈值 | 现象 |
|---|---|---|
| CO₂ 高 | >1000 ppm | 红灯 + 蜂鸣器三声 |
| 噪声高 | >55 dB（相对值） | 黄灯 + 蜂鸣器两声 |
| 综合指数高 | >75 | 红灯 |
| 温度高 | >30°C | 红灯 |
| 湿度低 | <30 %RH | 黄灯 |
| 距离近 | <20 cm | 绿灯 + 蜂鸣器一声 |

AQI 是本工程自定义加权指数，不是国家空气质量指数；噪声 dB 是相对值，未做声压级校准。SCD30 默认开启自动基线校准（ASC），长期室内使用建议每周放室外新鲜空气 10–20 分钟。

---

## 常见问题

| 现象 | 先查 | 处理 |
|---|---|---|
| OLED 不亮 | VCC/GND/SCL/SDA、地址 | 量 VCC=3.3V；SCL→PB6、SDA→PB7；0x3C/0x3D |
| 61:- | SCD30 供电/接线 | 6 针：VIN=5V、GND、SDA→PB7、SCL→PB6；RDY/3Vo 空 |
| 23:- | BH1750 供电/ADDR | VCC=3.3V；ADDR→GND；SCL/SDA 并联 |
| 3C:- | OLED 地址 | 少数是 0x3D；确认 OLED_ADDR |
| CO₂ 一直 -- | SCD30 供电/I²C | 确认 61:Y；换短杜邦线；VIN 5V 稳定 |
| Lux 一直 -- | BH1750 | ADDR→GND；VCC=3.3V |
| 噪声 0/66 | MAX9814 | OUT→PA1；VDD=3.3V；GND 共地 |
| Dist 一直 --/0/450 | HC-SR04 | 5V、TRIG→PB0、ECHO→1k/2k→PB1、共地 |
| 蜂鸣器一直响 | 触发极性 | 高电平模块；检查 PB15 是否被拉高 |
| 蜂鸣器不响 | VCC/极性 | 有源模块；高电平触发；VCC 3.3/5V |
| 按键没反应 | 按键另一端 | 必须接 GND；PA4/5/6 |
| 下载失败 | ST-Link/电源 | 见“编译与烧录” |

---

## 代码开关

在 `Core/Inc/main.h` 中：

```c
#define HW_ENABLE_BH1750        1   /* 有 BH1750 */
#define HW_ENABLE_SR04          1   /* 有 HC-SR04 */
#define HW_ENABLE_DHT22         0   /* 没有 DHT22 */
#define HW_BUZZER_ACTIVE_HIGH   1   /* 高电平触发蜂鸣器 */
```

- 没有 HC-SR04：把 `HW_ENABLE_SR04` 改成 `0`，开机显示 `DIST OFF`。
- 低电平蜂鸣器：把 `HW_BUZZER_ACTIVE_HIGH` 改成 `0`。
- 补 DHT22：`HW_ENABLE_DHT22=1`，DATA→PA0，并加上拉到 3.3V。

---

## 标定与二次开发

- 噪声 dB 是相对值（`Noise_ReadDB = 20·log10(RMS)`，参考 1 LSB），未经声压级标定。若需真实 dBSPL，用标准声压计在固定距离标定后，在 `noise.c` 里调整偏移。
- AQI 权重在 `App/aqi.c` 顶部宏里，可自行调整：
  - CO₂ 0.5（400 ppm→0，2000 ppm→100）
  - 噪声 0.3（20 dB→0，65 dB→100）
  - 温度舒适 0.1、湿度舒适 0.1
- 报警阈值在 `Core/Inc/main.h`：`ALARM_CO2_HIGH`、`ALARM_NOISE_HIGH`、`ALARM_AQI_HIGH` 等。
- ADC 与 PA1 在 `Drivers/Noise/noise.c` 里手工初始化，不走 CubeMX。若用 CubeMX 重新生成代码，需要在 .ioc 里手动加 ADC1 通道 1（PA1）。
- SCD30 6 针模块的 `3Vo` 是输出，不是输入；不要把它接到 3.3 V 电源轨。

---

## 更新记录

- 2026-10-23：适配 6 针 SCD30、BH1750、HC-SR04、高电平蜂鸣器；增加距离显示和 I²C 自检；修复 ADC 时钟；FreeRTOS 堆调整为 12 KB；补充烧录、测试和故障排查文档。

---

## 许可证与致谢

- 新写的驱动（`SCD30/`、`Noise/`、`App/aqi.*`）与整合代码：MIT。
- 骨架与其余驱动来自 [EnvMonitor](https://github.com/kennySzhucheng/EnvMonitor)。
- SCD30 协议依据 Sensirion 官方 Datasheet 实现，并参考 cherifon（MIT）、jdtadeusz 的 SCD30 驱动。
- ST HAL/CMSIS 库版权归 STMicroelectronics（BSD-3-Clause）。

详见 [ATTRIBUTION.md](ATTRIBUTION.md)。
