# 硬件接线、烧录与测试（详细版）

本文对应以下实际器件：

- STM32F103C8T6（Blue Pill）
- SCD30 **6 针模块**（`VIN/GND/SDA/SCL/RDY/3Vo`）
- BH1750（GY-302）
- OLED SSD1306 **4 针**
- MAX9814
- HC-SR04
- 高电平触发有源蜂鸣器模块
- 红/黄/绿 LED
- 3 个按键
- ST-Link
- 面包板

DHT22、ESP8266 为可选模块，当前未接、默认关闭。

---

## 1. 接线前必读

### 1.1 三条安全规则

1. **逻辑器件 3.3 V**：BH1750、OLED、MAX9814 接 3.3 V；SCD30 的 `VIN` 接 5 V；`3Vo` 是输出，不是电源输入。
2. **HC-SR04 必须 5 V**：Echo 是 5 V 输出，必须用 1 kΩ/2 kΩ 分压后再进 PB1；PB1 不是 5 V 容忍脚。
3. **所有 GND 共地**：接线时先拔 USB，接完检查再上电。

### 1.2 电源轨

多数 830 孔面包板的电源轨在中间断开，左半段和右半段不导通，需要各跨一根短线。

| 电源轨 | 接到 Blue Pill | 用途 |
|---|---|---|
| 上排红 | 3.3 V | BH1750、OLED、MAX9814、LED、按键上拉 |
| 上排蓝 | GND | 公共地 |
| 下排红 | 5 V | HC-SR04、SCD30 VIN、5 V 蜂鸣器 |
| 下排蓝 | GND | 公共地 |

- 上排蓝 GND 与下排蓝 GND 用短线连起来，做成共地。
- 上排红 3.3 V 与下排红 5 V 绝对不能连在一起。
- 用万用表确认：上红-上蓝约 3.3 V；下红-下蓝约 5 V；上蓝-下蓝通；上红-下红不通。

接线图集（`docs/images/wiring/`）：

- [00 系统原理图 PDF](images/wiring/00_system_schematic.pdf)
- [01 电源与主控](images/wiring/01_power_main.png)
- [02 I2C 总线](images/wiring/02_i2c_bus.png)
- [03 模拟与距离](images/wiring/03_analog_distance.png)
- [04 LED/蜂鸣器/按键](images/wiring/04_led_buzzer_keys.png)

![I2C 总线接法](images/wiring/02_i2c_bus.png)

---

## 2. 分步接线

### 第 1 步：只接电源轨

1. 不插任何模块，USB 先不接。
2. 按第 1.2 节把上排做成 3.3 V/GND、下排做成 5 V/GND，并跨接中间断开处。
3. 插上 USB，只给 Blue Pill 供电。
4. 量电压：上红-上蓝约 3.3 V；下红-下蓝约 5 V；上蓝-下蓝通；上红-下红不通。

检查点：电压不对不要接模块；上红和下红相通说明 3.3 V/5 V 短路，立即拔 USB。

### 第 2 步：接 SCD30（6 针，只接 4 根）

你的模块丝印为 `VIN、GND、SDA、SCL、RDY、3Vo`。它没有 `SEL`，已经固定为 I²C 模式。

| SCD30 引脚 | 作用 | 接法 |
|---|---|---|
| VIN | 电源输入（3–5 V） | 接 5 V |
| GND | 地 | 接 GND |
| SDA | I²C 数据 | 接 PB7 |
| SCL | I²C 时钟 | 接 PB6 |
| RDY | 数据就绪输出 | 不接 |
| 3Vo | 3.3 V 输出 | 不接（不要当电源输入） |

```text
SCD30 6针          Blue Pill
VIN   ───────────  5V
GND   ───────────  GND
SDA   ───────────  PB7
SCL   ───────────  PB6
RDY   ───────────  空着
3Vo   ───────────  空着
```

说明：

- `5 根线`是 7 针裸模块（`VDD/GND/SCL/SDA/RDY/PWM/SEL`）的接法，需要 `SEL→GND` 选择 I²C。
- 6 针模块没有 `SEL`，只接 4 根。
- 模块自带 10 kΩ I²C 上拉；如果总线较长或读数不稳，可再给 PB6/PB7 各并一只 4.7 kΩ 到 3.3 V。不要上拉到 5 V。

### 第 3 步：接 BH1750 和 OLED

| 模块 | 接法 |
|---|---|
| BH1750 | VCC→3.3V，GND→GND，SCL→PB6，SDA→PB7，ADDR→GND（0x23） |
| OLED | VCC→3.3V，GND→GND，SCL→PB6，SDA→PB7（0x3C） |

4 针 OLED 常见顺序是 `VCC/GND/SCL/SDA`，也有 `GND/VCC/SCL/SDA` 的；一定看丝印。

检查点：只接这三个 I²C 模块，上电看 OLED：`61:Y 23:Y 3C:Y`。三个都为 Y 再继续。

### 第 4 步：接 MAX9814

| MAX9814 | 接到 |
|---|---|
| VDD | 3.3 V |
| GND | GND |
| OUT | PA1 |
| GAIN | 先悬空 |
| AGC | 先悬空 |

OUT 是模拟输出，不要接 5 V，也不要接数字脚。

### 第 5 步：接 HC-SR04 和 Echo 分压

| HC-SR04 | 接到 |
|---|---|
| VCC | 5 V |
| GND | GND |
| TRIG | PB0 |
| ECHO | 1 kΩ → 节点 → PB1；节点再 2 kΩ → GND |

```text
HC-SR04 ECHO ──[1 kΩ]──┬──> PB1
                       │
                     [2 kΩ]
                       │
                      GND
```

- 1 kΩ 在上（Echo→节点），2 kΩ 在下（节点→GND），节点接 PB1。
- 2 kΩ 必须下地；否则没有分压。
- PB1 不是 5 V 容忍脚，Echo 不能直接接 PB1。
- Trig 用 3.3 V 多数模块能触发；如果距离一直无效，检查 5 V/GND，必要时加 3.3 V→5 V 电平转换。不要把 5 V 直接接 PB0。

### 第 6 步：接 LED

| 功能 | 接法 |
|---|---|
| 红灯 | PB12 → 330 Ω → LED 正极；负极→GND |
| 黄灯 | PB13 → 330 Ω → LED 正极；负极→GND |
| 绿灯 | PB14 → 330 Ω → LED 正极；负极→GND（<20 cm 亮） |

LED 长脚为正极，短脚为负极。只有 1 颗时接 PB12。

### 第 7 步：接高电平蜂鸣器

| 蜂鸣器模块 | 接到 |
|---|---|
| VCC | 3.3 V 或 5 V（按模块标注） |
| GND | GND |
| I/O | PB15 |

代码是高电平触发：PB15 高=响，低=关；上电初始低，不会一开机就长响。

如果模块实际是低电平触发，把 `Core/Inc/main.h` 里的 `HW_BUZZER_ACTIVE_HIGH` 改成 `0` 重编译。

### 第 8 步：接按键

| 按键 | 接法 |
|---|---|
| KEY1 | PA4 → 按键 → GND |
| KEY2 | PA5 → 按键 → GND |
| KEY3 | PA6 → 按键 → GND |

内部上拉，不需要外接电阻；按下为低电平。只有 1 个按键时接 PA4。

### 第 9 步：接 ST-Link

| ST-Link | Blue Pill |
|---|---|
| SWDIO | PA13 |
| SWCLK | PA14 |
| GND | GND |
| 3.3V | USB 供电时不接；板子没供电时才接 |

不要接 ST-Link 的 5 V。BOOT0 跳线=0，BOOT1=0。

---

## 3. 编译与烧录

### 3.1 环境

- Keil MDK-ARM（建议 5.24 或更高）
- ARM Compiler 5（AC5）
- Keil.STM32F1xx_DFP 2.2.0
- ST-Link 驱动

### 3.2 打开工程

```text
air-quality-monitor\MDK-ARM\EnvMonitor.uvprojx
```

### 3.3 下载配置

1. `Project → Options for Target`。
2. `Debug` 页选择 **ST-Link Debugger**。
3. `Settings`：`Port=SW`，`Max Clock=1 MHz`。
4. `Flash Download`：勾选 `Reset and Run`；确认有 `STM32F10x Med-density Flash` 算法，没有就 `Add`。
5. `Utilities`：可勾选 `Use Debug Driver`。

### 3.4 编译和下载

1. 按 `F7` 编译，应显示 `0 Error(s), 0 Warning(s)`。
2. 按 `F8` 下载；正常显示 `Programming Done / Verify OK`。
3. 下载完按一下复位。

编译输出在 `MDK-ARM/EnvMonitor/EnvMonitor.hex`。

### 3.5 下载失败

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

---

## 4. 上电自检

复位后 OLED 先显示约 2.5 秒：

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

## 5. 测试步骤

### 5.1 主页面

上电 5–10 秒后进入主页面；首轮采样前显示 `--` 是正常的。

```text
=== AIR QUALITY ===
CO2:  xxx ppm
T:xx.xxC H:xx.x%
Lux:xxxxx dB:xx
AQI:xx Good
WiFi:--      [1/5]
```

距离不在主页面；按 KEY1 翻到详情页（2/5）看 `Dist`。绿色 LED 在 <20 cm 时亮。

### 5.2 逐项测试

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

### 5.3 报警阈值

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

## 6. 故障排查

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
| 下载失败 | ST-Link/电源 | 见 3.5；检查 SWD/BOOT0/线 |

---

## 7. 代码开关与可选模块

在 `Core/Inc/main.h` 中：

```c
#define HW_ENABLE_BH1750        1   /* 有 BH1750 */
#define HW_ENABLE_SR04          1   /* 有 HC-SR04 */
#define HW_ENABLE_DHT22         0   /* 没有 DHT22 */
#define HW_BUZZER_ACTIVE_HIGH   1   /* 高电平触发蜂鸣器 */
```

- 没有 HC-SR04：把 `HW_ENABLE_SR04` 改成 `0`，开机显示 `DIST OFF`。
- 低电平蜂鸣器：把 `HW_BUZZER_ACTIVE_HIGH` 改成 `0`。
- 补 DHT22：`HW_ENABLE_DHT22=1`，DATA→PA0，并加上拉到 3.3 V。
- ESP8266 上云需要独立 3.3 V/500 mA、AT 固件和 WiFi/ThingSpeak 配置；当前上云只传温度、湿度、光照、距离四个量。

---

## 8. 版本与验证

当前代码在本机 Keil 5.24a / AC5 下编译结果：

- `0 Error(s), 0 Warning(s)`
- `Code=32390`，`RO-data=1246`，`RW-data=292`，`ZI-data=15524`
- ROM 约 33.13 KB / 64 KB，RAM 约 15.45 KB / 20 KB

本机生成的 `EnvMonitor.hex` SHA256：

```text
B885FB572BDD6435A37A5FDCFDA6CEFE0CD0122E7C9B554F5F4FCE2A291306E1
```

SHA256 只对应本机这次编译产物；重新编译后可能不同。
