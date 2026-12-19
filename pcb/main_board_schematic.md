# 主控板原理图设计文档（Main Carrier Board — DC24V + DRV8871 版）

> **对应工程**：[main_board_pcb.kicad_sch](file:///d:/Software/wst_water/water_station/pcb/main_board_pcb/main_board_pcb.kicad_sch) / [main_board_pcb.kicad_pcb](file:///d:/Software/wst_water/water_station/pcb/main_board_pcb/main_board_pcb.kicad_pcb)（生成器 [generate_main_sch.py](file:///d:/Software/wst_water/water_station/pcb/main_board_pcb/generate_main_sch.py)）  
> **固件对齐**：[src/config.h](file:///d:/Software/wst_water/water_station/src/config.h)、[src/SamplingController.cpp](file:///d:/Software/wst_water/water_station/src/SamplingController.cpp)

---

## 1. 概述与基本参数

| 项目 | 规格说明 |
| :--- | :--- |
| **板卡名称** | WST Water Station 主控载板（单核热脉冲 + 3路 24V H桥泵控一体机） |
| **PCB 尺寸与层数** | `160.0 × 72.0 mm`（与显示板同宽），2 层 FR4，板厚 `1.6 mm`，4× M3 安装孔（`H1~H4`） |
| **核心主控** | 插接式 **ESP32 DevKit V1（30-Pin，25.4 mm 排距）** |
| **电源输入** | **DC 24V**（`J1` 2P 5.08mm）→ 经保险/防反接输出 `+24V_VM` 供泵驱动，`XL1509-5.0E1` 降压至 `+5V_BUS` |
| **热式探头接口** | 3 路 `4P 3.81mm` 插拔端子（`J2~J4`）：`HEAT_OUT / VDD_OW / DQ_EXT / GND` |
| **24V 直流泵驱动** | 3 路 `DRV8871DDAR` H 桥驱动（支持正转采样 / Stage 9 反转排空），`2P 3.81mm` 端子（`J5~J7`：`M+ / M-`） |
| **显示板总线** | 1 路 `6P 3.81mm` 插拔端子（`J8`）：`+5V_BUS / +3V3 / SR_DATA / SR_CLK / SR_LATCH / GND` |

---

## 2. 系统总体原理框图

```mermaid
flowchart LR
    J1["J1: DC 24V 输入"] --> PROT["F1(PTC 4A) + D1(SS54)\nD2(SMBJ28A) + C1(100uF/35V)"]
    PROT -->|"+24V_VM"| DRV["3× DRV8871DDAR H桥\nR_ILIM=20k (3.2A限流)"]
    PROT --> BUCK["U1(XL1509-5.0E1) + L1(47uH)\nD3(SS34) + C3(220uF)"]
    BUCK -->|"+5V_BUS"| MCU["M1: ESP32 DevKit V1 (30P)\nPin L15 (VIN)"]
    BUCK -->|"+5V_BUS"| MON["R_MON1(20k) / R_MON2(10k)\nADC_5V_MON (GPIO34)"]

    BUCK -->|"+5V_BUS"| PMOS["3× 5V高边限流开关\nSY6280AAC (1.0A限流)"]
    MCU -->|"HEAT_EN1~3 (GPIO16/17/18)"| PMOS
    PMOS --> PROBES["J2~J4: 3× 探头 4P 3.81mm"]
    MCU <-->|"DQ_CH1~3 (GPIO25/26/27)\n4.7k + 100R + PESD3V3"| PROBES

    MCU -->|"M1~3 IN1/IN2\n(19/21, 22/32, 33/4)"| DRV
    DRV --> PUMPS["J5~J7: 3× 24V蠕动泵 2P 3.81mm\n(支持正转采样 / 反转排空)"]

    MCU -->|"SR_DATA(13) / CLK(14) / LATCH(23)"| J8["J8: 6P 3.81mm 显示板总线"]
    BUCK -->|"+5V_BUS"| J8
    MCU -->|"+3V3"| J8
```

---

## 3. ESP32 DevKit V1 (30-Pin) 完整引脚分配

| 排针脚位 | DevKit 丝印 | 原理图网络 | 固件宏定义 | 功能说明 |
| :---: | :---: | :--- | :--- | :--- |
| `L4` | `D34 (GPIO34)` | `ADC_5V_MON` | `PIN_5V_MON = 34` | `+5V_BUS` 电压监测（1/3 分压） |
| `L6` | `D32 (GPIO32)` | `M2_IN2` | `MOTOR_IN2_CH1 = 32` | 通道 2 蠕动泵 `DRV8871 IN2` |
| `L7` | `D33 (GPIO33)` | `M3_IN1` | `MOTOR_IN1_CH2 = 33` | 通道 3 蠕动泵 `DRV8871 IN1` |
| `L8` | `D25 (GPIO25)` | `DQ_CH1` | `THERMAL_DQ_1_PIN = 25` | 通道 1（次氯酸钠）1-Wire 数据线 |
| `L9` | `D26 (GPIO26)` | `DQ_CH2` | `THERMAL_DQ_2_PIN = 26` | 通道 2（碳源）1-Wire 数据线 |
| `L10` | `D27 (GPIO27)` | `DQ_CH3` | `THERMAL_DQ_3_PIN = 27` | 通道 3（聚合氯化铁）1-Wire 数据线 |
| `L11` | `D14 (GPIO14)` | `SR_CLK` | `SR_CLK_PIN = 14` | 74HCT595 移位时钟 (`SHCP`) |
| `L13` | `D13 (GPIO13)` | `SR_DATA` | `SR_DATA_PIN = 13` | 74HCT595 串行数据 (`DS`) |
| `L14` | `GND` | `GND` | — | 系统参考地 |
| `L15` | `VIN (5V)` | `+5V_BUS` | — | 5.0V 电源输入 |
| `R1` | `D23 (GPIO23)` | `SR_LATCH` | `SR_LATCH_PIN = 23` | 74HCT595 锁存时钟 (`STCP`) |
| `R2` | `D22 (GPIO22)` | `M2_IN1` | `MOTOR_IN1_CH1 = 22` | 通道 2 蠕动泵 `DRV8871 IN1` |
| `R5` | `D21 (GPIO21)` | `M1_IN2` | `MOTOR_IN2_CH0 = 21` | 通道 1 蠕动泵 `DRV8871 IN2` |
| `R6` | `D19 (GPIO19)` | `M1_IN1` | `MOTOR_IN1_CH0 = 19` | 通道 1 蠕动泵 `DRV8871 IN1` |
| `R7` | `D18 (GPIO18)` | `HEAT_EN3` | `THERMAL_HEAT_3_PIN = 18` | 通道 3 高边加热使能（`HIGH` 加热） |
| `R9` | `D17 (GPIO17)` | `HEAT_EN2` | `THERMAL_HEAT_2_PIN = 17` | 通道 2 高边加热使能（`HIGH` 加热） |
| `R10` | `D16 (GPIO16)` | `HEAT_EN1` | `THERMAL_HEAT_1_PIN = 16` | 通道 1 高边加热使能（`HIGH` 加热） |
| `R11` | `D4 (GPIO4)` | `M3_IN2` | `MOTOR_IN2_CH2 = 4` | 通道 3 蠕动泵 `DRV8871 IN2` |
| `R14` | `GND` | `GND` | — | 系统参考地 |
| `R15` | `3V3` | `+3V3` | — | 板载 LDO 3.3V 输出（供 1-Wire 上拉） |

---

## 4. DRV8871 H 桥驱动与控制真值表

- **限流电阻**：`R_ILIM = 20 kΩ` → 峰值限流 `I_LIM = 64 V·kΩ / 20 kΩ = 3.2 A`（覆盖 24V/18W 7953 电机启动浪涌，单路连续均值仅 `0.75A`，发热功率约 `0.32W`）。
- **上电防误转**：`DRV8871` 内部 `IN1/IN2` 自带 `100 kΩ` 下拉电阻，上电复位期间默认滑行停止。

| `IN1` | `IN2` | 电机状态 | 固件对应阶段 |
| :---: | :---: | :--- | :--- |
| `LOW` | `LOW` | 停止（Coast 滑行） | `Stage 1, 2, 4, 6, 8, 10` |
| `HIGH` | `LOW` | 正转（Forward 抽液采样） | `Stage 3, 5, 7` |
| `LOW` | `HIGH` | 反转（Reverse 管道排空） | `Stage 9` |

---

## 5. 主控板 BOM 物料清单

| 位号 | 型号 / 参数 | 封装 | 数量 | 备注 |
| :--- | :--- | :--- | :---: | :--- |
| `M1` | ESP32 DevKit V1 (30-Pin) | `2×15P 2.54mm` 母座 | 1 | 排距 25.4 mm |
| `U1` | XL1509-5.0E1 | `SOIC-8` | 1 | 12V→5V/2A Buck |
| `U_M1~3` | **DRV8871DDAR** | `HSOP-8-1EP` | 3 | 3.6A H 桥直流电机驱动 |
| `U_H1~3` | **SY6280AAC** | `SOT-23-5` | 3 | 5V 高边限流开关（替代 S8050+AO3401A） |
| `R_SET1~3` | 6.8kΩ | `0805` | 3 | SY6280 限流设置（1.0A） |
| `R_PD1~3` | 10kΩ | `0805` | 3 | EN 引脚下拉防误触发 |
| `D1` | SS54 | `SMC` | 1 | 24V 输入防反接（5A） |
| `D3` | SS34 | `SMA` | 1 | Buck 续流二极管 |
| `D2` | SMBJ28A | `SMB` | 1 | 24V TVS 瞬态抑制 |
| `ESD1~3` | PESD3V3 | `SOD-323` | 3 | 1-Wire ESD 保护 |
| `F1` | PTC 4A 自恢复保险 | `1812` | 1 | 24V 总线过流保护 |
| `L1` | 47uH / 3A 功率电感 | `12×12mm` | 1 | Buck 电感 |
| `C1, C_M1~3` | 100uF/35V | `6.3×7.7mm` 铝电解 | 4 | 24V 母线与电机储能退耦 |
| `C3` | 220uF/16V | `6.3×7.7mm` 铝电解 | 1 | 5V 输出滤波 |
| `C2, C_MON, C_MF1~3, C4` | 100nF (×5), 10uF (×1) | `0805` | 6 | 高频退耦电容 |
| `R_ILIM1~3` | 20kΩ | `0805` | 3 | DRV8871 3.2A 限流 |
| `R_MON1/2` | 20kΩ, 10kΩ | `0805` | 各1 | 5V 监测分压 |
| `R_V/OW/SR` | 10Ω, 4.7kΩ, 100Ω | `0805` | 各3 | 1-Wire 接口电阻 |
| `J1` | 2P 5.08mm 接线端子 | 插件 | 1 | DC 24V 电源输入 |
| `J2~J4` | 4P 3.81mm 插拔端子 | 插件 | 3 | 热式探头接口 |
| `J5~J7` | **2P 3.81mm 插拔端子** | 插件 | 3 | 24V 蠕动泵输出 (`M+ / M-`) |
| `J8` | 6P 3.81mm 插拔端子 | 插件 | 1 | 显示板总线接口 |
