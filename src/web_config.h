#pragma once

#include <Arduino.h>
#include "config.h"
#include "data_cache.h"

typedef void (*ParamUpdateCallback)(int idx, uint32_t expectedDurSec, uint32_t pumpWorkSec);

void web_config_init();
void web_config_loop();
void web_config_on_param_update(ParamUpdateCallback cb);

void web_config_update_bus_v5(float bus_v5, bool bus_v5_ok);
void web_config_update_sensor(int idx, const SensorDataCache& data);
void web_config_update_relay(int idx, bool active, int stage, uint8_t pump_dir, uint32_t on_count,
                             bool detected, bool manual_test, uint32_t test_remain_sec);

PumpDirection web_config_poll_manual_test(int idx, uint32_t nowMs, uint32_t* remainSecOut = nullptr);
