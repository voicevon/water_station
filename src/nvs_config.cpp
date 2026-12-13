#include "nvs_config.h"
#include <Preferences.h>

static Preferences s_prefs;

static const char NVS_NAMESPACE[]     = "station_cfg";
static const char NVS_KEY_CFG_VER[]   = "cfg_ver";
static const char NVS_KEY_SSID[]      = "sta_ssid";
static const char NVS_KEY_PASS[]      = "sta_pass";
static const char NVS_KEY_NAME[]      = "sta_name";
static const char NVS_KEY_BROKER[]    = "mqtt_broker";
static const char NVS_KEY_PORT[]      = "mqtt_port";
static const char NVS_KEY_MQTT_USER[] = "mqtt_user";
static const char NVS_KEY_MQTT_PASS[] = "mqtt_pass";

static constexpr uint32_t NVS_CONFIG_VERSION = 1;

static String   s_sta_ssid     = "";
static String   s_sta_password = "";
static String   s_station_name = "";
static String   s_mqtt_broker  = "";
static int      s_mqtt_port    = FACTORY_MQTT_PORT;
static String   s_mqtt_user    = "";
static String   s_mqtt_pass    = "";

static uint32_t s_expected_dur[SENSOR_COUNT]  = { DEFAULT_EXPECTED_DUR_CH0, DEFAULT_EXPECTED_DUR_CH1, DEFAULT_EXPECTED_DUR_CH2 };
static uint32_t s_pump_work_sec[SENSOR_COUNT] = { DEFAULT_PUMP_WORK_SEC, DEFAULT_PUMP_WORK_SEC, DEFAULT_PUMP_WORK_SEC };

static uint8_t  s_probe_type[SENSOR_COUNT]    = { DEFAULT_PROBE_TYPE_0, DEFAULT_PROBE_TYPE_1, DEFAULT_PROBE_TYPE_2 };
static float    s_empty_dt[SENSOR_COUNT]      = { 0.0f, 0.0f, 0.0f };
static float    s_ratio_liquid[SENSOR_COUNT]  = { STEEL_RATIO_LIQUID, STEEL_RATIO_LIQUID, CERAMIC_RATIO_LIQUID };
static float    s_ratio_empty[SENSOR_COUNT]   = { STEEL_RATIO_EMPTY,  STEEL_RATIO_EMPTY,  CERAMIC_RATIO_EMPTY  };

static float default_ratio_liquid_for(uint8_t pt) {
    return (pt == PROBE_CERAMIC) ? CERAMIC_RATIO_LIQUID : STEEL_RATIO_LIQUID;
}

static float default_ratio_empty_for(uint8_t pt) {
    return (pt == PROBE_CERAMIC) ? CERAMIC_RATIO_EMPTY : STEEL_RATIO_EMPTY;
}

void nvs_reset_to_factory_defaults() {
    Serial.println("[NvsConfig] Resetting and writing factory defaults to NVS...");

    s_sta_ssid     = FACTORY_WIFI_SSID;
    s_sta_password = FACTORY_WIFI_PASSWORD;
    s_station_name = FACTORY_DEVICE_NAME;
    s_mqtt_broker  = FACTORY_MQTT_BROKER;
    s_mqtt_port    = FACTORY_MQTT_PORT;
    s_mqtt_user    = FACTORY_MQTT_USERNAME;
    s_mqtt_pass    = FACTORY_MQTT_PASSWORD;

    s_prefs.putString(NVS_KEY_SSID,      s_sta_ssid);
    s_prefs.putString(NVS_KEY_PASS,      s_sta_password);
    s_prefs.putString(NVS_KEY_NAME,      s_station_name);
    s_prefs.putString(NVS_KEY_BROKER,    s_mqtt_broker);
    s_prefs.putInt(NVS_KEY_PORT,         s_mqtt_port);
    s_prefs.putString(NVS_KEY_MQTT_USER, s_mqtt_user);
    s_prefs.putString(NVS_KEY_MQTT_PASS, s_mqtt_pass);

    const uint32_t factory_dur[SENSOR_COUNT] = { DEFAULT_EXPECTED_DUR_CH0, DEFAULT_EXPECTED_DUR_CH1, DEFAULT_EXPECTED_DUR_CH2 };
    const uint8_t  factory_pt[SENSOR_COUNT]  = { DEFAULT_PROBE_TYPE_0, DEFAULT_PROBE_TYPE_1, DEFAULT_PROBE_TYPE_2 };

    for (int i = 0; i < SENSOR_COUNT; i++) {
        s_expected_dur[i]  = factory_dur[i];
        s_pump_work_sec[i] = DEFAULT_PUMP_WORK_SEC;
        s_probe_type[i]    = factory_pt[i];
        s_empty_dt[i]      = 0.0f;
        s_ratio_liquid[i]  = default_ratio_liquid_for(factory_pt[i]);
        s_ratio_empty[i]   = default_ratio_empty_for(factory_pt[i]);

        char k[16];
        snprintf(k, sizeof(k), "dur_%d", i);     s_prefs.putUInt(k, s_expected_dur[i]);
        snprintf(k, sizeof(k), "pump_%d", i);    s_prefs.putUInt(k, s_pump_work_sec[i]);
        snprintf(k, sizeof(k), "p_type_%d", i);  s_prefs.putUChar(k, s_probe_type[i]);
        snprintf(k, sizeof(k), "c_emp_r_%d", i); s_prefs.putFloat(k, s_empty_dt[i]);
        snprintf(k, sizeof(k), "c_liq_%d", i);   s_prefs.putFloat(k, s_ratio_liquid[i]);
        snprintf(k, sizeof(k), "c_emp_%d", i);   s_prefs.putFloat(k, s_ratio_empty[i]);
    }

    s_prefs.putUInt(NVS_KEY_CFG_VER, NVS_CONFIG_VERSION);
    Serial.println("[NvsConfig] Factory defaults written.");
}

void nvs_config_init() {
    s_prefs.begin(NVS_NAMESPACE, false);

    uint32_t saved_ver = s_prefs.getUInt(NVS_KEY_CFG_VER, 0);
    if (saved_ver != NVS_CONFIG_VERSION) {
        Serial.printf("[NvsConfig] Config version mismatch (%u vs %u).\n", saved_ver, NVS_CONFIG_VERSION);
        nvs_reset_to_factory_defaults();
    } else {
        s_sta_ssid     = s_prefs.getString(NVS_KEY_SSID,      FACTORY_WIFI_SSID);
        s_sta_password = s_prefs.getString(NVS_KEY_PASS,      FACTORY_WIFI_PASSWORD);
        s_station_name = s_prefs.getString(NVS_KEY_NAME,      FACTORY_DEVICE_NAME);
        s_mqtt_broker  = s_prefs.getString(NVS_KEY_BROKER,    FACTORY_MQTT_BROKER);
        s_mqtt_port    = s_prefs.getInt(NVS_KEY_PORT,         FACTORY_MQTT_PORT);
        s_mqtt_user    = s_prefs.getString(NVS_KEY_MQTT_USER, FACTORY_MQTT_USERNAME);
        s_mqtt_pass    = s_prefs.getString(NVS_KEY_MQTT_PASS, FACTORY_MQTT_PASSWORD);

        const uint32_t factory_dur[SENSOR_COUNT] = { DEFAULT_EXPECTED_DUR_CH0, DEFAULT_EXPECTED_DUR_CH1, DEFAULT_EXPECTED_DUR_CH2 };
        const uint8_t  factory_pt[SENSOR_COUNT]  = { DEFAULT_PROBE_TYPE_0, DEFAULT_PROBE_TYPE_1, DEFAULT_PROBE_TYPE_2 };

        for (int i = 0; i < SENSOR_COUNT; i++) {
            char k[16];
            snprintf(k, sizeof(k), "dur_%d", i);
            s_expected_dur[i] = s_prefs.getUInt(k, factory_dur[i]);
            snprintf(k, sizeof(k), "pump_%d", i);
            s_pump_work_sec[i] = s_prefs.getUInt(k, DEFAULT_PUMP_WORK_SEC);

            snprintf(k, sizeof(k), "p_type_%d", i);
            uint8_t pt = s_prefs.getUChar(k, factory_pt[i]);
            s_probe_type[i] = (pt == PROBE_CERAMIC) ? PROBE_CERAMIC : PROBE_STEEL;

            snprintf(k, sizeof(k), "c_emp_r_%d", i);
            float v = s_prefs.getFloat(k, 0.0f);
            s_empty_dt[i] = (v > 0.15f && v < 0.80f) ? v : 0.0f;

            float defLiq = default_ratio_liquid_for(s_probe_type[i]);
            float defEmp = default_ratio_empty_for(s_probe_type[i]);
            snprintf(k, sizeof(k), "c_liq_%d", i);
            float rl = s_prefs.getFloat(k, defLiq);
            snprintf(k, sizeof(k), "c_emp_%d", i);
            float re = s_prefs.getFloat(k, defEmp);
            if (re > 0.10f && rl < 0.95f && re < rl) {
                s_ratio_liquid[i] = rl;
                s_ratio_empty[i]  = re;
            } else {
                s_ratio_liquid[i] = defLiq;
                s_ratio_empty[i]  = defEmp;
            }
        }
    }

    Serial.printf("[NvsConfig] WiFi: %s, Station: %s, MQTT: %s:%d\n",
                  s_sta_ssid.c_str(), s_station_name.c_str(),
                  s_mqtt_broker.c_str(), s_mqtt_port);
}

String get_sta_ssid()     { return s_sta_ssid; }
String get_sta_password() { return s_sta_password; }
String get_station_name() { return s_station_name; }
String get_mqtt_broker()  { return s_mqtt_broker; }
int    get_mqtt_port()    { return s_mqtt_port; }
String get_mqtt_user()    { return s_mqtt_user; }
String get_mqtt_pass()    { return s_mqtt_pass; }

bool nvs_set_sta_ssid(const String& val) {
    if (val.length() == 0 || val == s_sta_ssid) return false;
    s_sta_ssid = val;
    s_prefs.putString(NVS_KEY_SSID, val);
    return true;
}

bool nvs_set_sta_password(const String& val) {
    if (val == s_sta_password) return false;
    s_sta_password = val;
    s_prefs.putString(NVS_KEY_PASS, val);
    return true;
}

bool nvs_set_station_name(const String& val) {
    if (val.length() == 0 || val == s_station_name) return false;
    s_station_name = val;
    s_prefs.putString(NVS_KEY_NAME, val);
    return true;
}

bool nvs_set_mqtt_broker(const String& val) {
    if (val.length() == 0 || val == s_mqtt_broker) return false;
    s_mqtt_broker = val;
    s_prefs.putString(NVS_KEY_BROKER, val);
    return true;
}

bool nvs_set_mqtt_port(int val) {
    if (val <= 0 || val > 65535 || val == s_mqtt_port) return false;
    s_mqtt_port = val;
    s_prefs.putInt(NVS_KEY_PORT, val);
    return true;
}

bool nvs_set_mqtt_user(const String& val) {
    if (val == s_mqtt_user) return false;
    s_mqtt_user = val;
    s_prefs.putString(NVS_KEY_MQTT_USER, val);
    return true;
}

bool nvs_set_mqtt_pass(const String& val) {
    if (val == s_mqtt_pass) return false;
    s_mqtt_pass = val;
    s_prefs.putString(NVS_KEY_MQTT_PASS, val);
    return true;
}

uint32_t get_expected_dur(int idx) {
    return (idx >= 0 && idx < SENSOR_COUNT) ? s_expected_dur[idx] : DEFAULT_EXPECTED_DUR_CH0;
}

uint32_t get_pump_work_sec(int idx) {
    return (idx >= 0 && idx < SENSOR_COUNT) ? s_pump_work_sec[idx] : DEFAULT_PUMP_WORK_SEC;
}

bool nvs_set_expected_dur(int idx, uint32_t val) {
    if (idx < 0 || idx >= SENSOR_COUNT || val == 0 || val == s_expected_dur[idx]) return false;
    s_expected_dur[idx] = val;
    char k[16];
    snprintf(k, sizeof(k), "dur_%d", idx);
    s_prefs.putUInt(k, val);
    return true;
}

bool nvs_set_pump_work_sec(int idx, uint32_t val) {
    if (idx < 0 || idx >= SENSOR_COUNT || val == 0 || val == s_pump_work_sec[idx]) return false;
    s_pump_work_sec[idx] = val;
    char k[16];
    snprintf(k, sizeof(k), "pump_%d", idx);
    s_prefs.putUInt(k, val);
    return true;
}

uint8_t get_probe_type(int ch) {
    return (ch >= 0 && ch < SENSOR_COUNT) ? s_probe_type[ch] : PROBE_STEEL;
}

float get_empty_delta_t(int ch) {
    return (ch >= 0 && ch < SENSOR_COUNT) ? s_empty_dt[ch] : 0.0f;
}

float get_channel_ratio_liquid(int ch) {
    return (ch >= 0 && ch < SENSOR_COUNT) ? s_ratio_liquid[ch] : STEEL_RATIO_LIQUID;
}

float get_channel_ratio_empty(int ch) {
    return (ch >= 0 && ch < SENSOR_COUNT) ? s_ratio_empty[ch] : STEEL_RATIO_EMPTY;
}

bool nvs_set_probe_type(int ch, uint8_t probe_type) {
    if (ch < 0 || ch >= SENSOR_COUNT) return false;
    uint8_t pt = (probe_type == PROBE_CERAMIC) ? PROBE_CERAMIC : PROBE_STEEL;
    s_probe_type[ch] = pt;
    char k[16];
    snprintf(k, sizeof(k), "p_type_%d", ch);
    s_prefs.putUChar(k, pt);
    nvs_set_empty_delta_t(ch, 0.0f);
    nvs_set_channel_ratios(ch, default_ratio_liquid_for(pt), default_ratio_empty_for(pt));
    return true;
}

bool nvs_set_empty_delta_t(int ch, float val) {
    if (ch < 0 || ch >= SENSOR_COUNT) return false;
    if (val != 0.0f && (val <= 0.15f || val >= 0.80f)) return false;
    s_empty_dt[ch] = val;
    char k[16];
    snprintf(k, sizeof(k), "c_emp_r_%d", ch);
    s_prefs.putFloat(k, val);
    return true;
}

bool nvs_set_channel_ratios(int ch, float ratio_liquid, float ratio_empty) {
    if (ch < 0 || ch >= SENSOR_COUNT) return false;
    if (ratio_empty <= 0.10f || ratio_liquid >= 0.95f || ratio_empty >= ratio_liquid) return false;
    s_ratio_liquid[ch] = ratio_liquid;
    s_ratio_empty[ch]  = ratio_empty;
    char k[16];
    snprintf(k, sizeof(k), "c_liq_%d", ch); s_prefs.putFloat(k, ratio_liquid);
    snprintf(k, sizeof(k), "c_emp_%d", ch); s_prefs.putFloat(k, ratio_empty);
    return true;
}
