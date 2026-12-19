#pragma once

// ============================================================
//  全局配置文件 — water_station (热脉冲传感器 + 继电器采样 + 网关一体机)
//  所有硬件参数、协议常量、网络配置的唯一来源
// ============================================================

#include <Arduino.h>

#define SENSOR_COUNT    3

// -------- 热式传感器硬件引脚定义（沿用 water_sensor_thermal） --------
// 3 路独立 1-Wire 18B20 数据线（CH1 次氯酸钠, CH2 碳源, CH3 聚合氯化铁）
#define THERMAL_DQ_1_PIN    25
#define THERMAL_DQ_2_PIN    26
#define THERMAL_DQ_3_PIN    27

// 3 路高边 P-MOS 加热使能（CH1 次氯酸钠, CH2 碳源, CH3 聚合氯化铁；HIGH = 加热, LOW = 断开）
#define THERMAL_HEAT_1_PIN  16
#define THERMAL_HEAT_2_PIN  17
#define THERMAL_HEAT_3_PIN  18

// 5V 加热母线电压监测（ADC1_CH6，20k / 10k 分压比 = 1/3）
#define PIN_5V_MON          34

// -------- 3路直流蠕动泵 DRV8871 H桥驱动 GPIO 引脚配置 --------
// 每路占用 IN1 / IN2 两根信号线：正转(H/L)、反转排空(L/H)、停止滑行(L/L)
#define MOTOR_IN1_CH0       19
#define MOTOR_IN2_CH0       21
#define MOTOR_IN1_CH1       22
#define MOTOR_IN2_CH1       32
#define MOTOR_IN1_CH2       33
#define MOTOR_IN2_CH2       4

enum PumpDirection : uint8_t {
    PUMP_STOP    = 0, // 停止 (IN1=LOW, IN2=LOW)
    PUMP_FORWARD = 1, // 正转采样 (IN1=HIGH, IN2=LOW)
    PUMP_REVERSE = 2  // 反转排空 (IN1=LOW, IN2=HIGH)
};

// -------- 两片 74HC595 级联扩展指示灯引脚（16 路输出） --------
#define SR_DATA_PIN         13  // DS (Serial Data Input)
#define SR_CLK_PIN          14  // SHCP (Shift Register Clock)
#define SR_LATCH_PIN        23  // STCP (Storage Register Latch)

// 74HC595 16 位输出位映射定义：
//   Bit  0 ~  9 : 10 步状态机阶段指示灯 (Stage 1 ~ 10，高电平点亮)
//   Bit 10 ~ 12 : 3 路传感器有液指示灯 (CH0 ~ CH2，高电平点亮)
//   Bit 13      : 载板运行状态指示灯 (原 PIN_LED_STAT，低电平点亮)
//   Bit 14 ~ 15 : 预留备用
#define SR_BIT_STAGE_BASE   0
#define SR_BIT_CH_BASE      10
#define SR_BIT_LED_STAT     13
#define SR_LED_STAT_ACTIVE_LOW 0

// ESP32 开发板板载 LED（GPIO2，高电平点亮：未连网灭，WiFi 慢闪 2s，MQTT 快闪 1s）
#define PIN_LED_ONBOARD     2

// -------- 探头封装类型（支持三路混合使用：2路不锈钢 + 1路陶瓷） --------
enum ProbeType : uint8_t {
    PROBE_STEEL   = 0, // 0.5mm 薄壁不锈钢管：10s 加热，frac(0→10/30s)
    PROBE_CERAMIC = 1  // 2.0mm 厚壁99刚玉陶瓷管：30s 加热，tail(10→30/60s)
};

// 出厂默认各通道封装类型（CH1 次氯酸钠 / CH2 碳源 默认不锈钢，CH3 聚合氯化铁 默认陶瓷）
#define DEFAULT_PROBE_TYPE_0    PROBE_STEEL
#define DEFAULT_PROBE_TYPE_1    PROBE_STEEL
#define DEFAULT_PROBE_TYPE_2    PROBE_CERAMIC

// -------- 热式传感时序与算法参数（按封装类型自适应） --------
#define THERMAL_SAMPLE_MS       1000UL  // 18B20 1Hz 非阻塞实时采样周期 (>750ms 12位转换)
#define THERMAL_PEAK_WINDOW_MS  5000UL  // 断电后峰值追踪窗口 5s (覆盖 2~3s 热传导滞后)
#define THERMAL_MIN_DROP_C      0.30f   // 冷却窗口最小有效降温幅度，防除零/异常扰动
#define THERMAL_CAL_SAMPLES     3       // 可选空管自动调参连续采样轮数
#define THERMAL_DEBOUNCE_COUNT  1       // 状态切换确认轮数
#define THERMAL_WDT_TIMEOUT_S   20      // 硬件看门狗 20 秒防干烧
#define THERMAL_MAX_SAFE_TEMP_C 85.0f   // 常规轮巡超温保护阈值 (℃)，超温立即关断加热
#define THERMAL_FAULT_MAX_ERR   3       // 18B20 连续无效读数次数门槛 (3s)，防单次干扰打断冷却
#define THERMAL_BUS_V5_MIN      4.20f   // 5V 加热母线欠压保护阈值 (V)
#define THERMAL_BUS_V5_MAX      5.60f   // 5V 加热母线过压保护阈值 (V)

// 0.5mm 不锈钢管参数（实测：空气 36~42%，静水 58~63%）
#define STEEL_HEAT_TIME_MS      10000UL // 10s 加热 (~15J)
#define STEEL_COOL_SKIP_MS      0UL     // 从峰值起算
#define STEEL_COOL_MID_MS       10000UL // 峰值后 10s
#define STEEL_COOL_END_MS       30000UL // 峰值后 30s
#define STEEL_RATIO_LIQUID      0.63f   // frac > 63% → 判有液
#define STEEL_RATIO_EMPTY       0.50f   // frac < 50% → 判空管

// 2.0mm 陶瓷管参数（实测：空气 ~66%，静水 ~82%，跳过前 10s 厚壁自身吸热）
#define CERAMIC_HEAT_TIME_MS    30000UL // 30s 加热 (~45J)
#define CERAMIC_COOL_SKIP_MS    10000UL // 跳过峰值后前 10s
#define CERAMIC_COOL_MID_MS     30000UL // 峰值后 30s
#define CERAMIC_COOL_END_MS     60000UL // 峰值后 60s
#define CERAMIC_RATIO_LIQUID    0.80f   // tail(10→30/60s) > 80% → 判有液
#define CERAMIC_RATIO_EMPTY     0.70f   // tail(10→30/60s) < 70% → 判空管

// -------- 10阶段采样与抽空时间常量配置 --------
#define STABILIZATION_TIME_SEC   180    // 稳定触发等待时间（秒，默认3分钟，对应 Stage 2）
#define WATER_LOST_DEBOUNCE_SEC  15     // 采样中途失水防抖时长（秒，Stage 3~7 连续失水达此时长触发排空）
#define SIGNAL_LOST_TIME_SEC     180    // 信号丢失等待触发抽空时间（秒，默认3分钟，对应 Stage 8 连续失水）
#define FINISHED_AUTO_RESET_SEC  600    // 结束后自动复位超时时间（秒，默认10分钟，对应 Stage 10）
#define DEFAULT_PUMP_WORK_SEC    10     // 默认单次泵工作时长（秒）
#define DEFAULT_SAFETY_FACTOR    0.75f  // 默认采样安全系数
#define MANUAL_PUMP_TEST_SEC     15     // 手动测试水泵单次运行时长（秒）
#define MANUAL_PUMP_TEST_MS      (MANUAL_PUMP_TEST_SEC * 1000UL)

// 默认各通道预期总时长（秒）：通道0(30m), 通道1(2.0h), 通道2(40m)
#define DEFAULT_EXPECTED_DUR_CH0 1800
#define DEFAULT_EXPECTED_DUR_CH1 7200
#define DEFAULT_EXPECTED_DUR_CH2 2400

// 多通道并发时，10 步阶段指示灯轮流切换周期（毫秒）
#define STAGE_LED_ROTATE_MS      3000UL

// -------- BLE 广播参数（Thermal Pulse v2 紧凑 16B 单包协议，供手机端监听） --------
#define SEND_INTERVAL_MS        1000UL
#define BLE_DEVICE_NAME         "FengBLE"
#define BLE_COMPANY_ID_LSB      0xFF
#define BLE_COMPANY_ID_MSB      0xFF
#define BLE_PROTOCOL_VERSION    0x02

// -------- MQTT 协议版本与缓冲区 --------
#define MQTT_PROTOCOL_VERSION   2
#define MQTT_BUFFER_SIZE        2048

// -------- WiFi 网络配置 --------
#define FACTORY_WIFI_SSID        "Juanjifen"
#define FACTORY_WIFI_PASSWORD    "12344321"

#define FACTORY_WIFI_AP_SSID     "AP_WaterStation"
#define FACTORY_WIFI_AP_PASSWORD "12344321"

// STA 断线重连：基础间隔起指数退避（20s→40s→80s→160s→320s 封顶）
#define WIFI_RECONNECT_BASE_MS           20000UL
#define WIFI_RECONNECT_BACKOFF_MAX_SHIFT 4

// -------- MQTT Broker & 设备命名配置 --------
#define FACTORY_DEVICE_NAME         "home"
#define FACTORY_MQTT_BROKER         "voicevon.vicp.io"
#define FACTORY_MQTT_PORT           1883
#define FACTORY_MQTT_USERNAME       "von"
#define FACTORY_MQTT_PASSWORD       ""
#define MQTT_RECONNECT_INTERVAL_MS  5000UL

// 系统状态 MQTT 动态心跳间隔（毫秒）：任意通道活跃 10s，全空闲 30s
#define STATUS_PUBLISH_ACTIVE_MS    10000UL
#define STATUS_PUBLISH_IDLE_MS      30000UL
