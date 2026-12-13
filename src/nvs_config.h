#pragma once

#include <Arduino.h>
#include "config.h"

/**
 * @brief 初始化 NVS 存储并加载所有配置项到内存缓存
 */
void nvs_config_init();
void nvs_reset_to_factory_defaults();

// ---- 基础网络与 MQTT 配置 ----
String get_sta_ssid();
String get_sta_password();
String get_station_name();
inline String get_device_name() { return get_station_name(); }
String get_mqtt_broker();
int    get_mqtt_port();
String get_mqtt_user();
String get_mqtt_pass();

bool nvs_set_sta_ssid(const String& val);
bool nvs_set_sta_password(const String& val);
bool nvs_set_station_name(const String& val);
inline bool nvs_set_device_name(const String& val) { return nvs_set_station_name(val); }
bool nvs_set_mqtt_broker(const String& val);
bool nvs_set_mqtt_port(int val);
bool nvs_set_mqtt_user(const String& val);
bool nvs_set_mqtt_pass(const String& val);

// ---- 3 路采样预期总时长与单次泵工作时长 ----
uint32_t get_expected_dur(int idx);
uint32_t get_pump_work_sec(int idx);
bool nvs_set_expected_dur(int idx, uint32_t val);
bool nvs_set_pump_work_sec(int idx, uint32_t val);

// ---- 每通道独立热式封装类型、标定与迟滞比例阈值配置（ch: 0~2） ----
uint8_t get_probe_type(int ch);
float   get_empty_delta_t(int ch);
float   get_channel_ratio_liquid(int ch);
float   get_channel_ratio_empty(int ch);

bool nvs_set_probe_type(int ch, uint8_t probe_type);
bool nvs_set_empty_delta_t(int ch, float val);
bool nvs_set_channel_ratios(int ch, float ratio_liquid, float ratio_empty);
