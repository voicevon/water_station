# LED 显示面板原理图设计文档（LED Display Board）

> **对应工程**：[led_board_pcb.kicad_sch](file:///d:/Software/wst_water/water_station/pcb/led_board_pcb/led_board_pcb.kicad_sch) / [led_board_pcb.kicad_pcb](file:///d:/Software/wst_water/water_station/pcb/led_board_pcb/led_board_pcb.kicad_pcb)（生成器 [generate_led_sch.py](file:///d:/Software/wst_water/water_station/pcb/led_board_pcb/generate_led_sch.py)）  
> **固件对齐**：[src/led_expander.cpp](file:///d:/Software/wst_water/water_station/src/led_expander.cpp)

---

## 1. 概述与基本参数

| 项目 | 规格说明 |
| :--- | :--- |
| **板卡名称** | WST Water Station 面板状态指示灯板 |
| **PCB 尺寸与层数** | `160.0 × 76.0 mm`，2 层 FR4，板厚 `1.6 mm`，4× M3 安装孔 |
| **板间接口** | `J1`：6P `3.81mm` 插拔端子（与主控板 `J8` 一一对应直连） |
| **核心驱动芯片** | 2 片 `74HCT595D`（`SOIC-16` 级联，`+5V_BUS` 供电，TTL 输入兼容 ESP32 `3.3V` 逻辑） |
| **指示灯规格** | 14 颗 **Ø8mm 直插高亮 LED**（正面直插，背面贴片驱动），统一高电平点亮 |
| **限流电阻** | 14 颗 `470Ω (0805)`（5V 下单灯电流约 `6 mA`） |

---

## 2. 6Pin 3.81mm 板间连接定义 (`J1` ↔ 主控板 `J8`)

| Pin | 网络名 | 方向 | 说明 |
| :---: | :--- | :---: | :--- |
| `1` | `+5V_BUS` | 输入 | 74HCT595D 供电与 14 颗 8mm LED 驱动电源 |
| `2` | `+3V3` | 预留 | 从主控板引出备用，本板暂未挂载负载 |
| `3` | `SR_DATA` | 输入 | ESP32 `GPIO13` → `U1.Pin14 (SER)` |
| `4` | `SR_CLK` | 输入 | ESP32 `GPIO14` → `U1/U2.Pin11 (SRCLK)` |
| `5` | `SR_LATCH` | 输入 | ESP32 `GPIO23` → `U1/U2.Pin12 (RCLK)` |
| `6` | `GND` | 电源地 | 共地参考 |

---

## 3. 16 位移位寄存器映射表（74HCT595D 级联）

| Bit | 芯片引脚 | 原理图网络 | LED 位号 | 面板丝印 / 含义 |
| :---: | :--- | :--- | :--- | :--- |
| `0` | `U1.QA (Pin 15)` | `SR_Q0` | `D_S1` | `S1_IDLE`（空闲等待） |
| `1` | `U1.QB (Pin 1)` | `SR_Q1` | `D_S2` | `S2_STAB`（待稳准备） |
| `2` | `U1.QC (Pin 2)` | `SR_Q2` | `D_S3` | `S3_HEAD`（正在取头样） |
| `3` | `U1.QD (Pin 3)` | `SR_Q3` | `D_S4` | `S4_WAIT2`（第1次延时） |
| `4` | `U1.QE (Pin 4)` | `SR_Q4` | `D_S5` | `S5_MID`（正在取中样） |
| `5` | `U1.QF (Pin 5)` | `SR_Q5` | `D_S6` | `S6_WAIT3`（第2次延时） |
| `6` | `U1.QG (Pin 6)` | `SR_Q6` | `D_S7` | `S7_TAIL`（正在取尾样） |
| `7` | `U1.QH (Pin 7)` | `SR_Q7` | `D_S8` | `S8_WAIT4`（采样完成等待） |
| `8` | `U2.QA (Pin 15)` | `SR_Q8` | `D_S9` | `S9_DRAIN`（管道排空） |
| `9` | `U2.QB (Pin 1)` | `SR_Q9` | `D_S10` | `S10_DONE`（采样结束） |
| `10` | `U2.QC (Pin 2)` | `SR_Q10` | `D_CH1` | `CH1_NaOCl`（次氯酸钠有液） |
| `11` | `U2.QD (Pin 3)` | `SR_Q11` | `D_CH2` | `CH2_Carbon`（碳源有液） |
| `12` | `U2.QE (Pin 4)` | `SR_Q12` | `D_CH3` | `CH3_FeCl3`（聚合氯化铁有液） |
| `13` | `U2.QF (Pin 5)` | `SR_Q13` | `D_STAT` | `STAT`（系统运行/加热状态） |
| `14~15` | `U2.QG, U2.QH` | — | — | 预留备用 |

> `U1.QH' (Pin 9)` 级联至 `U2.SER (Pin 14)`；`U1/U2` 的 `~SRCLR (Pin 10)` 接 `+5V_BUS`，`~OE (Pin 13)` 接 `GND`。

---

## 4. 显示板 BOM 物料清单

| 位号 | 型号 / 参数 | 封装 | 数量 | 备注 |
| :--- | :--- | :--- | :---: | :--- |
| `U1, U2` | `74HCT595D` | `SOIC-16` | 2 | 5V 供电，3.3V TTL 兼容 |
| `C1, C2` | `100nF` 陶瓷电容 | `0805` | 2 | 紧贴芯片 VCC-GND |
| `R1~R14` | `470Ω` 限流电阻 | `0805` | 14 | ~6 mA @ 5V |
| `D_S1~10, D_CH1~3, D_STAT` | **Ø8mm 直插高亮 LED** | `LED_D8.0mm` | 14 | 正面焊接 |
| `J1` | 6P `3.81mm` 插拔端子 | 插件 | 1 | 背面焊接，方便面板安装 |
