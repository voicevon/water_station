#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_log.h>
#include <esp_task_wdt.h>
#include <math.h>

#include "config.h"
#include "ThermalChannel.h"
#include "SamplingController.h"
#include "led_expander.h"
#include "ble_adv.h"
#include "wifi_mqtt.h"
#include "web_config.h"
#include "nvs_config.h"

// ============================================================
//  3 路热脉冲传感器 + 3 路继电器采样控制器实例化
// ============================================================
static ThermalChannel s_channels[SENSOR_COUNT] = {
    ThermalChannel(0, THERMAL_DQ_1_PIN, THERMAL_HEAT_1_PIN),
    ThermalChannel(1, THERMAL_DQ_2_PIN, THERMAL_HEAT_2_PIN),
    ThermalChannel(2, THERMAL_DQ_3_PIN, THERMAL_HEAT_3_PIN)
};

static SamplingController s_relays[SENSOR_COUNT] = {
    SamplingController(1, MOTOR_IN1_CH0, MOTOR_IN2_CH0, -1, DEFAULT_EXPECTED_DUR_CH0),
    SamplingController(2, MOTOR_IN1_CH1, MOTOR_IN2_CH1, -1, DEFAULT_EXPECTED_DUR_CH1),
    SamplingController(3, MOTOR_IN1_CH2, MOTOR_IN2_CH2, -1, DEFAULT_EXPECTED_DUR_CH2)
};

static inline void drive_motor_hbridge(int in1Pin, int in2Pin, PumpDirection dir) {
    if (dir == PUMP_FORWARD) {
        digitalWrite(in1Pin, HIGH);
        digitalWrite(in2Pin, LOW);
    } else if (dir == PUMP_REVERSE) {
        digitalWrite(in1Pin, LOW);
        digitalWrite(in2Pin, HIGH);
    } else {
        digitalWrite(in1Pin, LOW);
        digitalWrite(in2Pin, LOW);
    }
}

static const char* STAGE_REMARKS[10] = {
    "空闲等待",
    "待稳准备",
    "正在取头样",
    "第1次延时待命 (waiting_2)",
    "正在取中样",
    "第2次延时待命 (waiting_3)",
    "正在取尾样",
    "采样完成等待排空 (waiting_4)",
    "正在进行管道排空",
    "采样流程结束"
};

// ============================================================
//  分时轮巡加热调度状态机
// ============================================================
enum MeasurePhase : uint8_t {
    PH_START_PULSE = 0,
    PH_HEATING,
    PH_COOLDOWN
};

static uint8_t       s_active_ch            = 0;
static MeasurePhase  s_phase                = PH_START_PULSE;
static unsigned long s_slot_start           = 0;
static unsigned long s_phase_start          = 0;
static float         s_bus_v5               = 5.0f;
static bool          s_bus_v5_ok            = true;
static bool          s_has_first_sample     = false;

// MQTT 调试发布与系统状态发布计时
uint32_t      g_mqtt_publish_interval_ms = 1000UL;
unsigned long s_last_mqtt_publish_time   = 0;

static unsigned long s_last_send_time       = 0;
static unsigned long s_last_sample_time     = 0;
static bool          s_last_onboard_led_on  = false;

static uint32_t      s_lastStatusPublish    = 0;
static int           s_lastStages[SENSOR_COUNT] = { -1, -1, -1 };
static volatile bool s_forceStatusPublish   = false;

// 串口 CSV 采数 & 单通道阶跃测试状态
static bool          s_csv_log_enabled      = false;
static float         s_live_temp[SENSOR_COUNT] = { NAN, NAN, NAN };

static bool          s_step_active          = false;
static uint8_t       s_step_ch              = 0;
static bool          s_step_heating         = false;
static unsigned long s_step_start_ms        = 0;
static unsigned long s_step_heat_ms         = 60000UL;
static unsigned long s_step_cool_ms         = 180000UL;
static constexpr float STEP_MAX_SAFE_TEMP_C = 65.0f;

// ============================================================
//  板级辅助与协作钩子实现（声明于 ThermalChannel.h）
// ============================================================
static float read_5v_bus() {
    uint32_t mvSum = 0;
    for (int i = 0; i < 16; i++) {
        mvSum += analogReadMilliVolts(PIN_5V_MON);
    }
    return (mvSum / 16.0f) / 1000.0f * 3.0f;
}

void app_all_heaters_off() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        s_channels[i].heaterOff();
    }
}

void app_start_calibration(int ch) {
    if (ch < 0) {
        for (int i = 0; i < SENSOR_COUNT; i++) s_channels[i].startCalibration();
    } else if (ch < SENSOR_COUNT) {
        s_channels[ch].startCalibration();
    }
}

void app_reset_calibration(int ch) {
    if (ch < 0) {
        for (int i = 0; i < SENSOR_COUNT; i++) s_channels[i].resetCalibration();
    } else if (ch < SENSOR_COUNT) {
        s_channels[ch].resetCalibration();
    }
}

void app_sync_channel_ratios(int ch) {
    if (ch < 0 || ch >= SENSOR_COUNT) return;
    s_channels[ch].setRatios(get_channel_ratio_liquid(ch), get_channel_ratio_empty(ch));
}

void app_sync_channel_probe_type(int ch) {
    if (ch < 0 || ch >= SENSOR_COUNT) return;
    s_channels[ch].setProbeType((ProbeType)get_probe_type(ch));
    s_channels[ch].setEmptyDeltaT(get_empty_delta_t(ch));
    s_channels[ch].setRatios(get_channel_ratio_liquid(ch), get_channel_ratio_empty(ch));
}

bool app_is_any_calibrating() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        if (s_channels[i].isCalibrating()) return true;
    }
    return false;
}

uint8_t app_get_active_channel() { return s_active_ch; }
float   app_get_bus_voltage_5v() { return s_bus_v5; }

static bool is_any_heating() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        if (s_channels[i].isHeating()) return true;
    }
    return false;
}

// ============================================================
//  回调：MQTT / Web 更新采样参数
// ============================================================
static void handleConfigParamsFromMqtt(const float durationMin[SENSOR_COUNT], const float pumpSec[SENSOR_COUNT]) {
    bool updated = false;
    for (int i = 0; i < SENSOR_COUNT; i++) {
        float durM = durationMin[i];
        float pumpS = pumpSec[i];
        if (!isfinite(durM) || durM <= 0.0f || durM > 10080.0f ||
            !isfinite(pumpS) || pumpS <= 0.0f || pumpS > 86400.0f) {
            continue;
        }
        uint32_t newDur = (uint32_t)(durM * 60.0f);
        if (newDur < 1) newDur = 1;
        uint32_t newPump = (uint32_t)pumpS;
        if (newPump < 1) newPump = 1;

        s_relays[i].updateParameters(newDur, newPump);
        nvs_set_expected_dur(i, newDur);
        nvs_set_pump_work_sec(i, newPump);
        updated = true;
    }
    if (updated) {
        s_forceStatusPublish = true;
    }
}

static void handleParamUpdateFromWeb(int idx, uint32_t expectedDurSec, uint32_t pumpWorkSec) {
    if (idx < 0 || idx >= SENSOR_COUNT) return;
    s_relays[idx].updateParameters(expectedDurSec, pumpWorkSec);
    s_forceStatusPublish = true;
}

// ============================================================
//  发布全量系统与 3 路状态机快照 (w/<station>/up/status)
// ============================================================
static void publishSystemStatus(uint32_t nowMs, bool force) {
    bool anyActive = s_relays[0].active || s_relays[1].active || s_relays[2].active;
    uint32_t intervalMs = anyActive ? STATUS_PUBLISH_ACTIVE_MS : STATUS_PUBLISH_IDLE_MS;

    if (!force && (uint32_t)(nowMs - s_lastStatusPublish) < intervalMs) {
        return;
    }

    StaticJsonDocument<1536> doc;
    doc["uptime_seconds"] = nowMs / 1000UL;
    doc["ble_connected"]  = true; // 单核一体机直连本地传感器，恒为 true
    doc["bus_v5"]         = roundf(s_bus_v5 * 100.0f) / 100.0f;
    doc["bus_v5_ok"]      = s_bus_v5_ok;

    JsonArray sensorsArr = doc.createNestedArray("sensors");
    for (int i = 0; i < SENSOR_COUNT; i++) {
        int stg = s_relays[i].currentStage;
        const char* remark = (stg >= 1 && stg <= 10) ? STAGE_REMARKS[stg - 1] : "未知状态";
        const ThermalChannel& tc = s_channels[i];

        JsonObject chObj = sensorsArr.createNestedObject();
        chObj["id"]               = s_relays[i].id;
        chObj["active"]           = s_relays[i].active;
        chObj["stage"]            = stg;
        chObj["remark"]           = remark;
        chObj["pump_on"]          = (s_relays[i].lastPumpDir != PUMP_STOP);
        chObj["pump_dir"]         = (uint8_t)s_relays[i].lastPumpDir;
        chObj["on_count"]         = s_relays[i].onCount;
        chObj["detected"]         = s_relays[i].isDetected;
        chObj["expected_dur_sec"] = s_relays[i].expectedDuration;
        chObj["pump_work_sec"]    = s_relays[i].pumpWorkTime;
        chObj["rest_time_sec"]    = s_relays[i].getRestTime();
        chObj["stage_start_sec"]  = s_relays[i].stageStartTime;
        chObj["dry_elapsed_sec"]  = s_relays[i].getDryElapsedSec(nowMs);
        chObj["thermal_state"]    = (uint8_t)tc.getState();
        chObj["heating"]          = tc.isHeating();
        if (!isnan(tc.getTempNow())) {
            chObj["temp_c"] = roundf(tc.getTempNow() * 100.0f) / 100.0f;
        }
        if (tc.isCalibrated()) {
            chObj["cool_ratio"] = roundf(tc.getCoolRatio() * 1000.0f) / 1000.0f;
        }
    }

    String jsonPayload;
    serializeJson(doc, jsonPayload);
    if (mqtt_publish_status(jsonPayload.c_str())) {
        s_lastStatusPublish = nowMs;
    }
}

// ============================================================
//  硬件看门狗与热式传感调度
// ============================================================
static void init_hardware_wdt() {
#if defined(ESP_ARDUINO_VERSION) && (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
    esp_task_wdt_config_t wdtCfg = {
        .timeout_ms     = THERMAL_WDT_TIMEOUT_S * 1000,
        .idle_core_mask = 0,
        .trigger_panic  = true
    };
    esp_task_wdt_reconfigure(&wdtCfg);
#else
    esp_task_wdt_init(THERMAL_WDT_TIMEOUT_S, true);
#endif
    esp_task_wdt_add(NULL);
}

static void run_1hz_sampler(unsigned long now) {
    if (now - s_last_sample_time < THERMAL_SAMPLE_MS) return;
    s_last_sample_time = now;

    s_bus_v5    = read_5v_bus();
    s_bus_v5_ok = true;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        float t = s_channels[i].readTempC();
        s_channels[i].requestTemp();
        s_live_temp[i] = ThermalChannel::isValidTemp(t) ? t : NAN;
        if (!s_step_active) {
            s_channels[i].onTempSample(t, now);
        }
    }
    s_has_first_sample = true;

    if (s_csv_log_enabled || s_step_active) {
        char tbuf[SENSOR_COUNT][16];
        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (isnan(s_live_temp[i])) tbuf[i][0] = '\0';
            else snprintf(tbuf[i], sizeof(tbuf[i]), "%.2f", s_live_temp[i]);
        }
        uint8_t cur_ch = s_step_active ? (s_step_ch + 1) : (s_active_ch + 1);
        Serial.printf("CSV,%lu,%.2f,%u,%s,%u,%s,%u,%s,%u\n",
                      now, s_bus_v5, cur_ch,
                      tbuf[0], s_channels[0].isHeating() ? 1 : 0,
                      tbuf[1], s_channels[1].isHeating() ? 1 : 0,
                      tbuf[2], s_channels[2].isHeating() ? 1 : 0);
    }
}

static unsigned long get_channel_slot_ms(uint8_t ch_idx) {
    unsigned long sum_base  = 0;
    unsigned long req_cycle = 0;
    for (int i = 0; i < SENSOR_COUNT; i++) {
        unsigned long base = s_channels[i].getHeatMs() + 5000UL;
        sum_base += base;
        unsigned long margin = (s_channels[i].getProbeType() == PROBE_CERAMIC) ? 8000UL : 5000UL;
        unsigned long need   = s_channels[i].getHeatMs() + s_channels[i].getCoolEndMs() + margin;
        if (need > req_cycle) req_cycle = need;
    }
    unsigned long my_base = s_channels[ch_idx].getHeatMs() + 5000UL;
    if (req_cycle > sum_base) {
        unsigned long extra = (req_cycle - sum_base + SENSOR_COUNT - 1) / SENSOR_COUNT;
        return my_base + extra;
    }
    return my_base;
}

static void run_thermal_scheduler(unsigned long now) {
    if (!s_has_first_sample) return;

    ThermalChannel& ch = s_channels[s_active_ch];
    switch (s_phase) {
        case PH_START_PULSE: {
            app_all_heaters_off();
            s_slot_start  = now;
            s_phase_start = now;
            s_phase = ch.startPulse(now) ? PH_HEATING : PH_COOLDOWN;
            break;
        }
        case PH_HEATING: {
            if (!ch.isHeating()) {
                app_all_heaters_off();
                s_phase = PH_COOLDOWN;
            } else if (now - s_phase_start >= ch.getHeatMs()) {
                ch.endHeating(now);
                app_all_heaters_off();
                s_phase = PH_COOLDOWN;
            }
            break;
        }
        case PH_COOLDOWN: {
            if (now - s_slot_start >= get_channel_slot_ms(s_active_ch)) {
                s_active_ch = (s_active_ch + 1) % SENSOR_COUNT;
                s_phase     = PH_START_PULSE;
            }
            break;
        }
    }
}

static void reset_all_channel_cooling() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        s_channels[i].resetCooling();
    }
}

static void handle_serial_commands(unsigned long now) {
    static char   cmd_buf[64];
    static size_t cmd_len = 0;

    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\r') continue;
        if (c == '\n') {
            cmd_buf[cmd_len] = '\0';
            cmd_len = 0;
            if (cmd_buf[0] == '\0') continue;

            if (strcmp(cmd_buf, "log on") == 0) {
                s_csv_log_enabled = true;
                Serial.println("# CSV,ms,v5,active_ch,ch1_t,ch1_heat,ch2_t,ch2_heat,ch3_t,ch3_heat");
            } else if (strcmp(cmd_buf, "log off") == 0) {
                s_csv_log_enabled = false;
                Serial.println("# CSV log stopped");
            } else if (strcmp(cmd_buf, "step stop") == 0) {
                if (s_step_active) {
                    app_all_heaters_off();
                    reset_all_channel_cooling();
                    s_step_active  = false;
                    s_step_heating = false;
                    s_phase        = PH_START_PULSE;
                    Serial.println("# STEP stopped");
                }
            } else if (strncmp(cmd_buf, "step ", 5) == 0) {
                int ch_num = 0, heat_s = 60, cool_s = 180;
                int parsed = sscanf(cmd_buf + 5, "%d %d %d", &ch_num, &heat_s, &cool_s);
                if (parsed >= 1 && ch_num >= 1 && ch_num <= SENSOR_COUNT) {
                    uint8_t ch_idx = (uint8_t)(ch_num - 1);
                    if (!s_has_first_sample || !s_channels[ch_idx].isOnline() ||
                        !ThermalChannel::isValidTemp(s_live_temp[ch_idx])) {
                        Serial.printf("# STEP CH%d rejected: sensor offline!\n", ch_num);
                        continue;
                    }
                    if (heat_s < 5)   heat_s = 5;
                    if (heat_s > 120) heat_s = 120;
                    if (cool_s < 10)  cool_s = 10;
                    if (cool_s > 600) cool_s = 600;
                    app_all_heaters_off();
                    reset_all_channel_cooling();
                    s_step_active     = true;
                    s_step_ch         = ch_idx;
                    s_step_heating    = true;
                    s_step_heat_ms    = (unsigned long)heat_s * 1000UL;
                    s_step_cool_ms    = (unsigned long)cool_s * 1000UL;
                    s_step_start_ms   = now;
                    s_csv_log_enabled = true;
                    s_channels[s_step_ch].heaterOn();
                    Serial.printf("# STEP started CH%d heat=%ds cool=%ds\n", ch_num, heat_s, cool_s);
                }
            }
        } else if (cmd_len + 1 < sizeof(cmd_buf)) {
            cmd_buf[cmd_len++] = c;
        }
    }
}

static void run_step_test(unsigned long now) {
    unsigned long elapsed = now - s_step_start_ms;
    if (s_step_heating) {
        if (!ThermalChannel::isValidTemp(s_live_temp[s_step_ch])) {
            app_all_heaters_off();
            reset_all_channel_cooling();
            s_step_heating = false;
            s_step_active  = false;
            s_phase        = PH_START_PULSE;
            return;
        }
        if (elapsed >= s_step_heat_ms || s_live_temp[s_step_ch] >= STEP_MAX_SAFE_TEMP_C) {
            app_all_heaters_off();
            s_step_heating = false;
        }
    } else if (elapsed >= s_step_heat_ms + s_step_cool_ms) {
        app_all_heaters_off();
        reset_all_channel_cooling();
        s_step_active = false;
        s_phase       = PH_START_PULSE;
    }
}

// ============================================================
//  Setup & Loop
// ============================================================
void setup() {
    // 0. 第一时间锁存安全电平：关闭所有加热器与继电器，消除上电毛刺
    pinMode(THERMAL_HEAT_1_PIN, OUTPUT); digitalWrite(THERMAL_HEAT_1_PIN, LOW);
    pinMode(THERMAL_HEAT_2_PIN, OUTPUT); digitalWrite(THERMAL_HEAT_2_PIN, LOW);
    pinMode(THERMAL_HEAT_3_PIN, OUTPUT); digitalWrite(THERMAL_HEAT_3_PIN, LOW);

    for (int i = 0; i < SENSOR_COUNT; i++) {
        digitalWrite(s_relays[i].in1Pin, LOW);
        digitalWrite(s_relays[i].in2Pin, LOW);
        pinMode(s_relays[i].in1Pin, OUTPUT);
        pinMode(s_relays[i].in2Pin, OUTPUT);
    }

    led_expander_init();

    pinMode(PIN_LED_ONBOARD, OUTPUT);
    digitalWrite(PIN_LED_ONBOARD, LOW);

    esp_log_level_set("*", ESP_LOG_NONE);

    Serial.begin(115200);
    delay(500);
    Serial.println("\n====================================================");
    Serial.println("water_station: Single-CPU Thermal Sensor + Relay + BLE/MQTT");
    Serial.printf("DQ Pins:    %d, %d, %d\n", THERMAL_DQ_1_PIN, THERMAL_DQ_2_PIN, THERMAL_DQ_3_PIN);
    Serial.printf("HEAT Pins:  %d, %d, %d\n", THERMAL_HEAT_1_PIN, THERMAL_HEAT_2_PIN, THERMAL_HEAT_3_PIN);
    Serial.printf("MOTOR Pins: CH1(%d,%d), CH2(%d,%d), CH3(%d,%d)\n",
                  MOTOR_IN1_CH0, MOTOR_IN2_CH0, MOTOR_IN1_CH1, MOTOR_IN2_CH1, MOTOR_IN1_CH2, MOTOR_IN2_CH2);
    Serial.printf("74HC595:    DATA=%d, CLK=%d, LATCH=%d\n", SR_DATA_PIN, SR_CLK_PIN, SR_LATCH_PIN);
    Serial.println("====================================================");

    // 1. 启动 Web 配置服务器（内部初始化 NVS）
    web_config_on_param_update(handleParamUpdateFromWeb);
    web_config_init();

    // 2. 加载采样周期参数到 SamplingController
    for (int i = 0; i < SENSOR_COUNT; i++) {
        s_relays[i].updateParameters(get_expected_dur(i), get_pump_work_sec(i));
    }

    // 3. 初始化 5V ADC 与 3 路 ThermalChannel
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_5V_MON, ADC_11db);
    s_bus_v5    = read_5v_bus();
    s_bus_v5_ok = true;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        s_channels[i].begin();
        s_channels[i].setProbeType((ProbeType)get_probe_type(i));
        s_channels[i].setEmptyDeltaT(get_empty_delta_t(i));
        s_channels[i].setRatios(get_channel_ratio_liquid(i), get_channel_ratio_empty(i));
    }

    s_active_ch        = 0;
    s_phase            = PH_START_PULSE;
    s_slot_start       = millis();
    s_phase_start      = s_slot_start;
    s_last_sample_time = s_slot_start;
    s_has_first_sample = false;

    // 4. 启动 WiFi / MQTT 与 BLE 广播
    wifi_mqtt_on_config_params(handleConfigParamsFromMqtt);
    wifi_mqtt_init();
    ble_init();

    // 5. 启动 20s 硬件看门狗
    init_hardware_wdt();
}

void loop() {
    esp_task_wdt_reset();
    unsigned long now = millis();

    // 0. 处理串口调试指令
    handle_serial_commands(now);

    // 1. 热脉冲 1Hz 采样 + 分时加热脉冲调度
    run_1hz_sampler(now);
    if (s_step_active) {
        run_step_test(now);
    } else {
        run_thermal_scheduler(now);
    }

    // 2. 驱动 Web Server 与 WiFi/MQTT
    web_config_loop();
    wifi_mqtt_loop(now);

    // 3. 本地直连数据流：ThermalChannel -> SamplingController -> DRV8871 H桥输出
    bool sensorStates[SENSOR_COUNT];
    PumpDirection autoPumpDir[SENSOR_COUNT];
    PumpDirection manualTestDir[SENSOR_COUNT];
    uint32_t manualTestRemainSec[SENSOR_COUNT];
    PumpDirection physicalPumpDir[SENSOR_COUNT];
    static PumpDirection lastAutoPumpDir[SENSOR_COUNT] = { PUMP_STOP, PUMP_STOP, PUMP_STOP };

    for (int i = 0; i < SENSOR_COUNT; i++) {
        sensorStates[i] = s_channels[i].isDetected();
        autoPumpDir[i]  = s_relays[i].update(sensorStates[i]);

        if (autoPumpDir[i] != lastAutoPumpDir[i]) {
            bool wasStopped = (lastAutoPumpDir[i] == PUMP_STOP);
            lastAutoPumpDir[i] = autoPumpDir[i];
            if (wasStopped && autoPumpDir[i] != PUMP_STOP) {
                Serial.printf("[MAIN] Pump %d started (dir=%u), publishing photo take trigger.\n", i, (unsigned)autoPumpDir[i]);
                mqtt_publish_photo_take(get_station_name(), s_relays[i].id);
            }
        }

        manualTestDir[i]   = web_config_poll_manual_test(i, now, &manualTestRemainSec[i]);
        physicalPumpDir[i] = (manualTestDir[i] != PUMP_STOP) ? manualTestDir[i] : autoPumpDir[i];
        drive_motor_hbridge(s_relays[i].in1Pin, s_relays[i].in2Pin, physicalPumpDir[i]);
        led_expander_set_channel(i, s_relays[i].isDetected);
    }

    // 4. 74HC595 10 步阶段指示灯轮流显示 + 载板状态灯
    int activeIndices[SENSOR_COUNT];
    int activeCount = 0;
    for (int i = 0; i < SENSOR_COUNT; i++) {
        if (s_relays[i].active) {
            activeIndices[activeCount++] = i;
        }
    }

    static int ledRotateCursor = 0;
    static uint32_t lastLedRotateMs = 0;
    int activeStage = 1;
    if (activeCount == 0) {
        ledRotateCursor = 0;
        lastLedRotateMs = now;
        activeStage = 1;
    } else if (activeCount == 1) {
        ledRotateCursor = 0;
        lastLedRotateMs = now;
        activeStage = s_relays[activeIndices[0]].currentStage;
    } else {
        if ((uint32_t)(now - lastLedRotateMs) >= STAGE_LED_ROTATE_MS) {
            lastLedRotateMs = now;
            ledRotateCursor = (ledRotateCursor + 1) % activeCount;
        }
        activeStage = s_relays[activeIndices[ledRotateCursor]].currentStage;
    }
    led_expander_set_stage(activeStage);

    bool statLedOn = false;
    if (is_any_heating()) {
        statLedOn = true;
    } else if (wifi_is_connected()) {
        statLedOn = mqtt_is_connected() ? ((now % 1000) < 500) : ((now % 2000) < 1000);
    }
    led_expander_set_stat(statLedOn);
    led_expander_flush();

    // 5. ESP32 板载 LED (GPIO2)
    bool onboardLedOn = false;
    if (wifi_is_connected()) {
        onboardLedOn = mqtt_is_connected() ? ((now % 1000) < 500) : ((now % 2000) < 1000);
    }
    if (onboardLedOn != s_last_onboard_led_on) {
        s_last_onboard_led_on = onboardLedOn;
        digitalWrite(PIN_LED_ONBOARD, onboardLedOn ? HIGH : LOW);
    }

    // 6. 1Hz 更新 Web 缓存、BLE v2 广播与可选 MQTT 调试流
    if (now - s_last_send_time >= SEND_INTERVAL_MS) {
        s_last_send_time = now;

        SensorDataCache caches[SENSOR_COUNT];
        ThermalBleFrame bleFrame = {};
        bleFrame.active_ch   = s_active_ch;
        bleFrame.bus_v5      = s_bus_v5;
        bleFrame.bus_v5_ok   = s_bus_v5_ok;
        bleFrame.calibrating = app_is_any_calibrating();

        for (int i = 0; i < SENSOR_COUNT; i++) {
            const ThermalChannel& ch = s_channels[i];
            SensorDataCache& cache = caches[i];
            cache.detected     = ch.isDetected();
            cache.t_now        = ch.getTempNow();
            cache.t0           = ch.getT0();
            cache.t1           = ch.getT1();
            cache.t_peak       = ch.getTPeak();
            cache.t_start      = ch.getTCoolStart();
            cache.t_mid        = ch.getTCoolMid();
            cache.t_end        = ch.getTCoolEnd();
            cache.cycle_id     = ch.getCycleId();
            cache.delta_t      = ch.getDeltaT();
            cache.dropMid      = ch.getDropMid();
            cache.dropEnd      = ch.getDropEnd();
            cache.cool_ratio   = ch.getCoolRatio();
            cache.empty_dt     = ch.getEmptyDeltaT();
            cache.ratio_liquid = ch.getRatioLiquid();
            cache.ratio_empty  = ch.getRatioEmpty();
            cache.calibrated   = ch.isCalibrated();
            cache.calibrating  = ch.isCalibrating();
            cache.state        = (uint8_t)ch.getState();
            cache.probe_type   = (uint8_t)ch.getProbeType();
            cache.online       = ch.isOnline();
            cache.heating      = ch.isHeating();
            web_config_update_sensor(i, cache);

            bleFrame.temp_c[i]     = cache.t_now;
            bleFrame.cool_ratio[i] = cache.cool_ratio;
            bleFrame.has_ratio[i]  = cache.calibrated;
            bleFrame.state[i]      = cache.state;
            bleFrame.heating[i]    = cache.heating;
            bleFrame.probe_type[i] = cache.probe_type;
        }
        web_config_update_bus_v5(s_bus_v5, s_bus_v5_ok);
        ble_update(bleFrame);

        if (now - s_last_mqtt_publish_time >= g_mqtt_publish_interval_ms) {
            s_last_mqtt_publish_time = now;
            mqtt_publish_thermal(caches, s_bus_v5, s_bus_v5_ok, s_active_ch, bleFrame.calibrating);
        }
    }

    // 7. 更新 Web 继电器状态缓存 & 检测状态跳变推送 MQTT up/status
    bool shouldPublishStatus = false;
    if (s_forceStatusPublish) {
        s_forceStatusPublish = false;
        shouldPublishStatus = true;
    }

    static bool lastDetectedStates[SENSOR_COUNT] = { false, false, false };
    static bool lastMqttConnected = false;
    bool curMqttConnected = mqtt_is_connected();
    if (curMqttConnected && !lastMqttConnected) {
        shouldPublishStatus = true;
    }
    lastMqttConnected = curMqttConnected;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        if (s_relays[i].currentStage != s_lastStages[i]) {
            s_lastStages[i] = s_relays[i].currentStage;
            shouldPublishStatus = true;
        }
        if (sensorStates[i] != lastDetectedStates[i]) {
            lastDetectedStates[i] = sensorStates[i];
            shouldPublishStatus = true;
        }
        web_config_update_relay(
            i,
            s_relays[i].active,
            s_relays[i].currentStage,
            (uint8_t)physicalPumpDir[i],
            s_relays[i].onCount,
            sensorStates[i],
            manualTestDir[i] != PUMP_STOP,
            manualTestRemainSec[i]
        );
    }

    publishSystemStatus(now, shouldPublishStatus);
    delay(10);
}
