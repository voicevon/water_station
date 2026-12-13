#pragma once

#include <Arduino.h>
#include "config.h"

/**
 * @brief 两片 74HC595 级联 16 位 LED 扩展驱动
 *  Bit  0 ~  9 : 10 步状态机阶段灯 (Stage 1 ~ 10)
 *  Bit 10 ~ 12 : 3 路传感器有液指示灯 (CH0 ~ CH2)
 *  Bit 13      : 载板运行状态指示灯 (SR_LED_STAT_ACTIVE_LOW 可配)
 */
void led_expander_init();
void led_expander_set_stage(int activeStage);
void led_expander_set_channel(int ch, bool on);
void led_expander_set_stat(bool on);
void led_expander_flush();
