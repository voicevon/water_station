#pragma once

#include <Arduino.h>
#include "data_cache.h"

typedef void (*ConfigParamsCallback)(const float durationMin[SENSOR_COUNT], const float pumpSec[SENSOR_COUNT]);

void wifi_mqtt_init();
void wifi_mqtt_loop(unsigned long current_time);
void wifi_mqtt_request_reconnect();
void wifi_mqtt_on_config_params(ConfigParamsCallback cb);

bool mqtt_publish_thermal(const SensorDataCache* channels,
                          float bus_v5,
                          bool bus_v5_ok,
                          uint8_t active_ch,
                          bool calibrating);
bool mqtt_publish_status(const char* jsonPayload);
bool mqtt_publish_photo_take(const String& targetStation, int channel);

bool mqtt_is_connected();
bool wifi_is_connected();
