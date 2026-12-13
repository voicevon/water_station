#include "led_expander.h"

static uint16_t s_shadowMask = 0;
static uint16_t s_lastFlushedMask = 0xFFFF;

static void write_bit(uint8_t bit, bool high) {
    if (bit >= 16) return;
    if (high) {
        s_shadowMask |= (1U << bit);
    } else {
        s_shadowMask &= ~(1U << bit);
    }
}

void led_expander_init() {
    pinMode(SR_DATA_PIN, OUTPUT);
    pinMode(SR_CLK_PIN, OUTPUT);
    pinMode(SR_LATCH_PIN, OUTPUT);
    digitalWrite(SR_DATA_PIN, LOW);
    digitalWrite(SR_CLK_PIN, LOW);
    digitalWrite(SR_LATCH_PIN, LOW);

    s_shadowMask = 0;
    led_expander_set_stat(false);
    s_lastFlushedMask = ~s_shadowMask; // 强制首次 flush
    led_expander_flush();
}

void led_expander_set_stage(int activeStage) {
    for (int stage = 1; stage <= 10; stage++) {
        write_bit(SR_BIT_STAGE_BASE + (stage - 1), stage == activeStage);
    }
}

void led_expander_set_channel(int ch, bool on) {
    if (ch < 0 || ch >= SENSOR_COUNT) return;
    write_bit(SR_BIT_CH_BASE + ch, on);
}

void led_expander_set_stat(bool on) {
    bool level = SR_LED_STAT_ACTIVE_LOW ? !on : on;
    write_bit(SR_BIT_LED_STAT, level);
}

void led_expander_flush() {
    if (s_shadowMask == s_lastFlushedMask) return;
    s_lastFlushedMask = s_shadowMask;

    digitalWrite(SR_LATCH_PIN, LOW);
    shiftOut(SR_DATA_PIN, SR_CLK_PIN, MSBFIRST, (uint8_t)(s_shadowMask >> 8));
    shiftOut(SR_DATA_PIN, SR_CLK_PIN, MSBFIRST, (uint8_t)(s_shadowMask & 0xFF));
    digitalWrite(SR_LATCH_PIN, HIGH);
}
