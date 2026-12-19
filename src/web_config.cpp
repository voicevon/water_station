#include "web_config.h"
#include "nvs_config.h"
#include "wifi_mqtt.h"
#include "ThermalChannel.h"
#include "index_html.h"

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>

static WebServer s_server(80);
static DNSServer s_dnsServer;

struct RelayCache {
    bool     active          = false;
    int      stage           = 1;
    uint8_t  pump_dir        = PUMP_STOP;
    uint32_t on_count        = 0;
    bool     detected        = false;
    bool     manual_test     = false;
    uint32_t test_remain_sec = 0;
};

static SensorDataCache s_sensorCache[SENSOR_COUNT];
static RelayCache      s_relayCache[SENSOR_COUNT];
static float           s_busV5   = 5.0f;
static bool            s_busV5Ok = true;

static PumpDirection s_manualTestDir[SENSOR_COUNT]     = { PUMP_STOP, PUMP_STOP, PUMP_STOP };
static uint32_t      s_manualTestStartMs[SENSOR_COUNT] = { 0, 0, 0 };

static ParamUpdateCallback s_paramCb = nullptr;
static bool     s_pendingRestart     = false;
static uint32_t s_restartAtMs        = 0;

void web_config_on_param_update(ParamUpdateCallback cb) {
    s_paramCb = cb;
}

void web_config_update_bus_v5(float bus_v5, bool bus_v5_ok) {
    s_busV5   = bus_v5;
    s_busV5Ok = bus_v5_ok;
}

void web_config_update_sensor(int idx, const SensorDataCache& data) {
    if (idx >= 0 && idx < SENSOR_COUNT) {
        s_sensorCache[idx] = data;
    }
}

void web_config_update_relay(int idx, bool active, int stage, uint8_t pump_dir, uint32_t on_count,
                             bool detected, bool manual_test, uint32_t test_remain_sec) {
    if (idx < 0 || idx >= SENSOR_COUNT) return;
    s_relayCache[idx].active          = active;
    s_relayCache[idx].stage           = stage;
    s_relayCache[idx].pump_dir        = pump_dir;
    s_relayCache[idx].on_count        = on_count;
    s_relayCache[idx].detected        = detected;
    s_relayCache[idx].manual_test     = manual_test;
    s_relayCache[idx].test_remain_sec = test_remain_sec;
}

PumpDirection web_config_poll_manual_test(int idx, uint32_t nowMs, uint32_t* remainSecOut) {
    if (idx < 0 || idx >= SENSOR_COUNT) {
        if (remainSecOut) *remainSecOut = 0;
        return PUMP_STOP;
    }
    if (s_manualTestDir[idx] == PUMP_STOP) {
        if (remainSecOut) *remainSecOut = 0;
        return PUMP_STOP;
    }
    uint32_t elapsed = nowMs - s_manualTestStartMs[idx];
    if (elapsed >= MANUAL_PUMP_TEST_MS) {
        s_manualTestDir[idx] = PUMP_STOP;
        if (remainSecOut) *remainSecOut = 0;
        return PUMP_STOP;
    }
    if (remainSecOut) {
        uint32_t remainMs = MANUAL_PUMP_TEST_MS - elapsed;
        *remainSecOut = (remainMs + 999UL) / 1000UL;
    }
    return s_manualTestDir[idx];
}

static void handle_get_data() {
    StaticJsonDocument<2048> doc;
    doc["wifi_connected"] = wifi_is_connected();
    doc["mqtt_connected"] = mqtt_is_connected();
    doc["sta_ip"]         = wifi_is_connected() ? WiFi.localIP().toString() : String("0.0.0.0");
    doc["ap_ip"]          = WiFi.softAPIP().toString();
    doc["station_name"]   = get_station_name();
    doc["bus_v5"]         = roundf(s_busV5 * 100.0f) / 100.0f;
    doc["bus_v5_ok"]      = s_busV5Ok;
    doc["active_ch"]      = app_get_active_channel();
    doc["calibrating"]    = app_is_any_calibrating();
    doc["uptime_sec"]     = millis() / 1000UL;

    JsonArray relArr = doc.createNestedArray("relays");
    for (int i = 0; i < SENSOR_COUNT; i++) {
        JsonObject r = relArr.createNestedObject();
        r["id"]              = i + 1;
        r["active"]          = s_relayCache[i].active;
        r["stage"]           = s_relayCache[i].stage;
        r["pump_dir"]        = s_relayCache[i].pump_dir;
        r["pump_on"]         = (s_relayCache[i].pump_dir != PUMP_STOP);
        r["on_count"]        = s_relayCache[i].on_count;
        r["detected"]        = s_relayCache[i].detected;
        r["manual_test"]     = s_relayCache[i].manual_test;
        r["test_remain_sec"] = s_relayCache[i].test_remain_sec;
    }

    JsonArray chArr = doc.createNestedArray("channels");
    for (int i = 0; i < SENSOR_COUNT; i++) {
        const SensorDataCache& s = s_sensorCache[i];
        JsonObject c = chArr.createNestedObject();
        c["ch"]           = i + 1;
        c["t_now"]        = isnan(s.t_now)  ? 0.0f : roundf(s.t_now * 100.0f) / 100.0f;
        c["t0"]           = isnan(s.t0)     ? 0.0f : roundf(s.t0 * 100.0f) / 100.0f;
        c["t1"]           = isnan(s.t1)     ? 0.0f : roundf(s.t1 * 100.0f) / 100.0f;
        c["t_peak"]       = isnan(s.t_peak) ? 0.0f : roundf(s.t_peak * 100.0f) / 100.0f;
        c["cool_ratio"]   = roundf(s.cool_ratio * 1000.0f) / 1000.0f;
        c["delta_t"]      = roundf(s.delta_t * 100.0f) / 100.0f;
        c["ratio_liquid"] = roundf(s.ratio_liquid * 100.0f) / 100.0f;
        c["ratio_empty"]  = roundf(s.ratio_empty * 100.0f) / 100.0f;
        c["empty_dt"]     = roundf(s.empty_dt * 1000.0f) / 1000.0f;
        c["state"]        = s.state;
        c["probe_type"]   = s.probe_type;
        c["online"]       = s.online;
        c["heating"]      = s.heating;
        c["calibrated"]   = s.calibrated;
        c["calibrating"]  = s.calibrating;
        c["detected"]     = s.detected;
    }

    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

static void handle_get_sysconfig() {
    StaticJsonDocument<512> doc;
    doc["sta_ssid"]     = get_sta_ssid();
    doc["sta_pass"]     = get_sta_password();
    doc["station_name"] = get_station_name();
    doc["mqtt_broker"]  = get_mqtt_broker();
    doc["mqtt_port"]    = get_mqtt_port();
    doc["mqtt_user"]    = get_mqtt_user();
    doc["mqtt_pass"]    = get_mqtt_pass();

    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

static void handle_post_sysconfig() {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
        return;
    }
    StaticJsonDocument<512> doc;
    if (deserializeJson(doc, s_server.arg("plain"))) {
        s_server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }

    const char* action = doc["action"] | "save";
    if (strcmp(action, "reset") == 0) {
        nvs_reset_to_factory_defaults();
        s_server.send(200, "application/json", "{\"status\":\"ok\",\"restarting\":true}");
        s_pendingRestart = true;
        s_restartAtMs = millis() + 600UL;
        return;
    }

    if (doc.containsKey("sta_ssid"))     nvs_set_sta_ssid(doc["sta_ssid"].as<String>());
    if (doc.containsKey("sta_pass"))     nvs_set_sta_password(doc["sta_pass"].as<String>());
    if (doc.containsKey("station_name")) nvs_set_station_name(doc["station_name"].as<String>());
    if (doc.containsKey("mqtt_broker"))  nvs_set_mqtt_broker(doc["mqtt_broker"].as<String>());
    if (doc.containsKey("mqtt_port"))    nvs_set_mqtt_port(doc["mqtt_port"].as<int>());
    if (doc.containsKey("mqtt_user"))    nvs_set_mqtt_user(doc["mqtt_user"].as<String>());
    if (doc.containsKey("mqtt_pass"))    nvs_set_mqtt_pass(doc["mqtt_pass"].as<String>());

    s_server.send(200, "application/json", "{\"status\":\"ok\",\"restarting\":true}");
    s_pendingRestart = true;
    s_restartAtMs = millis() + 600UL;
}

static void handle_wifi_scan() {
    int n = WiFi.scanNetworks();
    StaticJsonDocument<1024> doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < n && i < 15; i++) {
        JsonObject o = arr.createNestedObject();
        o["ssid"] = WiFi.SSID(i);
        o["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

static void handle_get_paramconfig() {
    StaticJsonDocument<512> doc;
    JsonArray arr = doc.createNestedArray("channels");
    for (int i = 0; i < SENSOR_COUNT; i++) {
        JsonObject o = arr.createNestedObject();
        o["ch"]       = i + 1;
        o["dur_min"]  = roundf((get_expected_dur(i) / 60.0f) * 10.0f) / 10.0f;
        o["pump_sec"] = get_pump_work_sec(i);
    }
    String json;
    serializeJson(doc, json);
    s_server.send(200, "application/json", json);
}

static void handle_post_paramconfig() {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
        return;
    }
    StaticJsonDocument<512> doc;
    if (deserializeJson(doc, s_server.arg("plain"))) {
        s_server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    JsonArray arr = doc["channels"].as<JsonArray>();
    if (arr.isNull() || arr.size() < SENSOR_COUNT) {
        s_server.send(400, "application/json", "{\"error\":\"invalid channels\"}");
        return;
    }
    for (int i = 0; i < SENSOR_COUNT; i++) {
        float durMin  = arr[i]["dur_min"] | 30.0f;
        uint32_t pumpS = arr[i]["pump_sec"] | DEFAULT_PUMP_WORK_SEC;
        if (durMin < 0.1f) durMin = 0.1f;
        if (durMin > 10080.0f) durMin = 10080.0f;
        if (pumpS < 1) pumpS = 1;
        if (pumpS > 3600) pumpS = 3600;
        uint32_t durSec = (uint32_t)(durMin * 60.0f);
        if (durSec < 1) durSec = 1;

        nvs_set_expected_dur(i, durSec);
        nvs_set_pump_work_sec(i, pumpS);
        if (s_paramCb) {
            s_paramCb(i, durSec, pumpS);
        }
    }
    s_server.send(200, "application/json", "{\"status\":\"ok\"}");
}

static void handle_post_pump_test() {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
        return;
    }
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, s_server.arg("plain"))) {
        s_server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    int ch = doc["ch"] | -1;
    uint8_t dir = doc["dir"] | (doc["enable"] ? (uint8_t)PUMP_FORWARD : (uint8_t)PUMP_STOP);
    if (ch < 0 || ch >= SENSOR_COUNT || dir > PUMP_REVERSE) {
        s_server.send(400, "application/json", "{\"error\":\"invalid ch or dir\"}");
        return;
    }
    s_manualTestDir[ch] = (PumpDirection)dir;
    if (s_manualTestDir[ch] != PUMP_STOP) {
        s_manualTestStartMs[ch] = millis();
    }
    s_server.send(200, "application/json", "{\"status\":\"ok\"}");
}

static void handle_post_calibrate() {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
        return;
    }
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, s_server.arg("plain"))) {
        s_server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    const char* action = doc["action"] | "start";
    int ch = doc["ch"] | -1;
    if (strcmp(action, "reset") == 0) {
        app_reset_calibration(ch);
    } else {
        app_start_calibration(ch);
    }
    s_server.send(200, "application/json", "{\"status\":\"ok\"}");
}

static void handle_post_thermal() {
    if (!s_server.hasArg("plain")) {
        s_server.send(400, "application/json", "{\"error\":\"empty body\"}");
        return;
    }
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, s_server.arg("plain"))) {
        s_server.send(400, "application/json", "{\"error\":\"invalid json\"}");
        return;
    }
    int ch = doc["ch"] | -1;
    if (ch < 0 || ch >= SENSOR_COUNT) {
        s_server.send(400, "application/json", "{\"error\":\"invalid ch\"}");
        return;
    }
    if (doc.containsKey("probe_type")) {
        uint8_t pt = doc["probe_type"].as<uint8_t>();
        nvs_set_probe_type(ch, pt);
        app_sync_channel_probe_type(ch);
    }
    if (doc.containsKey("ratio_liquid") && doc.containsKey("ratio_empty")) {
        float rl = doc["ratio_liquid"].as<float>();
        float re = doc["ratio_empty"].as<float>();
        if (nvs_set_channel_ratios(ch, rl, re)) {
            app_sync_channel_ratios(ch);
        }
    }
    s_server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void web_config_init() {
    nvs_config_init();

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(FACTORY_WIFI_AP_SSID, FACTORY_WIFI_AP_PASSWORD);
    IPAddress apIP = WiFi.softAPIP();
    Serial.printf("[WebConfig] AP started: %s, IP: %s\n", FACTORY_WIFI_AP_SSID, apIP.toString().c_str());

    s_dnsServer.start(53, "*", apIP);

    s_server.on("/", HTTP_GET, []() {
        s_server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
    });
    s_server.on("/api/data",        HTTP_GET,  handle_get_data);
    s_server.on("/api/sysconfig",   HTTP_GET,  handle_get_sysconfig);
    s_server.on("/api/sysconfig",   HTTP_POST, handle_post_sysconfig);
    s_server.on("/api/scan",        HTTP_GET,  handle_wifi_scan);
    s_server.on("/api/paramconfig", HTTP_GET,  handle_get_paramconfig);
    s_server.on("/api/paramconfig", HTTP_POST, handle_post_paramconfig);
    s_server.on("/api/pump_test",   HTTP_POST, handle_post_pump_test);
    s_server.on("/api/calibrate",   HTTP_POST, handle_post_calibrate);
    s_server.on("/api/thermal",     HTTP_POST, handle_post_thermal);

    s_server.onNotFound([]() {
        s_server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
    });

    s_server.begin();
    Serial.println("[WebConfig] HTTP Server started on port 80.");
}

void web_config_loop() {
    s_dnsServer.processNextRequest();
    s_server.handleClient();

    if (s_pendingRestart && (int32_t)(millis() - s_restartAtMs) >= 0) {
        app_all_heaters_off();
        digitalWrite(MOTOR_IN1_CH0, LOW); digitalWrite(MOTOR_IN2_CH0, LOW);
        digitalWrite(MOTOR_IN1_CH1, LOW); digitalWrite(MOTOR_IN2_CH1, LOW);
        digitalWrite(MOTOR_IN1_CH2, LOW); digitalWrite(MOTOR_IN2_CH2, LOW);
        delay(200);
        ESP.restart();
    }
}
