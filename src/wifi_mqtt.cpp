#include "wifi_mqtt.h"
#include "config.h"
#include "nvs_config.h"
#include "ThermalChannel.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <atomic>

static WiFiClient   s_espClient;
static PubSubClient s_mqttClient(s_espClient);

static unsigned long    s_last_wifi_reconnect_attempt = 0;
static uint8_t          s_wifi_fail_count             = 0;
static unsigned long    s_last_mqtt_reconnect_attempt = 0;
static volatile bool    s_mqtt_connecting             = false;
static SemaphoreHandle_t s_mqttMutex                  = NULL;

static IPAddress        s_resolved_broker_ip(0, 0, 0, 0);
static unsigned long    s_last_dns_resolve_ms         = 0;

// 控制指令触发的热脉冲调试数据发布开关 (w/<station>/up/sensor)
static volatile bool    s_mqtt_send_enabled           = false;
static std::atomic<bool> s_pending_restart(false);
static ConfigParamsCallback s_config_cb               = nullptr;

class MqttLock {
public:
    explicit MqttLock(SemaphoreHandle_t mtx, TickType_t ticks = pdMS_TO_TICKS(50))
        : _mtx(mtx), _locked(false) {
        if (_mtx) {
            _locked = (xSemaphoreTake(_mtx, ticks) == pdTRUE);
        }
    }
    ~MqttLock() {
        if (_locked && _mtx) xSemaphoreGive(_mtx);
    }
    bool locked() const { return _locked; }
private:
    SemaphoreHandle_t _mtx;
    bool _locked;
};

static IPAddress resolve_broker_ip() {
    String broker = get_mqtt_broker();
    IPAddress ip;
    if (ip.fromString(broker)) {
        return ip;
    }

    if (broker.endsWith(".local")) {
        String host = broker.substring(0, broker.length() - 6);
        if (MDNS.begin("wst_station")) {
            IPAddress mdnsIp = MDNS.queryHost(host.c_str(), 1500);
            if (mdnsIp[0] != 0) {
                Serial.printf("[mDNS] Resolved %s -> %s\n", broker.c_str(), mdnsIp.toString().c_str());
                return mdnsIp;
            }
        }
    }

    if (WiFi.hostByName(broker.c_str(), ip)) {
        Serial.printf("[DNS] Resolved %s -> %s\n", broker.c_str(), ip.toString().c_str());
        return ip;
    }
    return IPAddress(0, 0, 0, 0);
}

static void handle_cmd_topic(const char* payload_str) {
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, payload_str);
    if (error) {
        Serial.printf("[MQTT Cmd] JSON parse error: %s\n", error.c_str());
        return;
    }

    const char* target = doc["target"];
    if (!target) return;

    bool forRelay  = (strcmp(target, "relay") == 0  || strcmp(target, "all") == 0);
    bool forSensor = (strcmp(target, "sensor") == 0 || strcmp(target, "all") == 0);
    if (!forRelay && !forSensor) return;

    const char* action = doc["action"];
    if (!action) return;

    if (strcmp(action, "restart") == 0) {
        if (millis() < 15000UL) {
            Serial.println("[MQTT Cmd] WARN: Ignoring restart within 15s boot cooldown!");
            return;
        }
        const char* cmd_id = doc["cmd_id"] | "";
        const char* fromTag = forRelay ? "relay" : "sensor";
        String ack_topic = String("w/") + get_station_name() + "/up/ack";
        char ack_buf[256];
        snprintf(ack_buf, sizeof(ack_buf),
                 "{\"cmd_id\":\"%s\",\"from\":\"%s\",\"action\":\"restart\",\"status\":\"accept\",\"event\":\"restarting\",\"name\":\"%s\"}",
                 cmd_id, fromTag, get_station_name().c_str());
        s_mqttClient.publish(ack_topic.c_str(), ack_buf);
        s_pending_restart.store(true);
        return;
    }

    if (forSensor) {
        if (strcmp(action, "start") == 0) {
            s_mqtt_send_enabled = true;
            int interval_sec = doc["interval"] | 1;
            if (interval_sec < 1) interval_sec = 1;
            extern uint32_t g_mqtt_publish_interval_ms;
            g_mqtt_publish_interval_ms = (uint32_t)interval_sec * 1000UL;
            extern unsigned long s_last_mqtt_publish_time;
            s_last_mqtt_publish_time = 0;
            Serial.printf("[MQTT] Thermal debug stream ENABLED, interval=%ds\n", interval_sec);
            return;
        }
        if (strcmp(action, "stop") == 0) {
            s_mqtt_send_enabled = false;
            Serial.println("[MQTT] Thermal debug stream DISABLED");
            return;
        }
        if (strcmp(action, "calibrate") == 0) {
            const char* cmd_id = doc["cmd_id"] | "";
            int ch = doc["ch"] | -1;
            app_start_calibration(ch);
            String ack_topic = String("w/") + get_station_name() + "/up/ack";
            char ack_buf[256];
            snprintf(ack_buf, sizeof(ack_buf),
                     "{\"cmd_id\":\"%s\",\"from\":\"sensor\",\"action\":\"calibrate\",\"status\":\"accept\",\"event\":\"calibrating\",\"name\":\"%s\"}",
                     cmd_id, get_station_name().c_str());
            s_mqttClient.publish(ack_topic.c_str(), ack_buf);
            return;
        }
    }
}

static void handle_config_topic(const char* payload_str) {
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, payload_str);
    if (error) {
        Serial.printf("[MQTT Config] JSON parse error: %s\n", error.c_str());
        return;
    }
    JsonArrayConst durArr = doc["duration_min"].as<JsonArrayConst>();
    JsonArrayConst pumpArr = doc["pump_sec"].as<JsonArrayConst>();
    if (durArr.isNull() || pumpArr.isNull() || durArr.size() < SENSOR_COUNT || pumpArr.size() < SENSOR_COUNT) {
        Serial.println("[MQTT Config] WARN: Invalid config payload arrays.");
        return;
    }
    float durs[SENSOR_COUNT];
    float pumps[SENSOR_COUNT];
    for (int i = 0; i < SENSOR_COUNT; i++) {
        durs[i]  = durArr[i].as<float>();
        pumps[i] = pumpArr[i].as<float>();
    }
    if (s_config_cb) {
        s_config_cb(durs, pumps);
    }
}

static void mqtt_callback(char* topic, byte* payload, unsigned int length) {
    char payload_str[256];
    unsigned int len = length < 255 ? length : 255;
    memcpy(payload_str, payload, len);
    payload_str[len] = '\0';

    String topicStr(topic);
    String cmd_topic    = String("w/") + get_station_name() + "/down/cmd";
    String config_topic = String("w/") + get_station_name() + "/down/config";

    if (topicStr == cmd_topic) {
        handle_cmd_topic(payload_str);
    } else if (topicStr == config_topic) {
        handle_config_topic(payload_str);
    }
}

static void mqtt_connect_task(void* pvParameters) {
    (void)pvParameters;
    unsigned long now = millis();
    if (s_resolved_broker_ip[0] == 0 || (now - s_last_dns_resolve_ms > 300000UL)) {
        s_last_dns_resolve_ms = now;
        IPAddress tempIP = resolve_broker_ip();
        if (tempIP[0] != 0) {
            s_resolved_broker_ip = tempIP;
        }
    }

    {
        MqttLock lock(s_mqttMutex);
        if (lock.locked()) {
            if (s_resolved_broker_ip[0] != 0) {
                s_mqttClient.setServer(s_resolved_broker_ip, get_mqtt_port());
            } else {
                s_mqttClient.setServer(get_mqtt_broker().c_str(), get_mqtt_port());
            }

            uint64_t efuse_mac = ESP.getEfuseMac();
            char client_id[24];
            snprintf(client_id, sizeof(client_id), "wst_stn_%02X%02X%02X%02X%02X%02X",
                     (unsigned)((efuse_mac >> 0) & 0xFF),
                     (unsigned)((efuse_mac >> 8) & 0xFF),
                     (unsigned)((efuse_mac >> 16) & 0xFF),
                     (unsigned)((efuse_mac >> 24) & 0xFF),
                     (unsigned)((efuse_mac >> 32) & 0xFF),
                     (unsigned)((efuse_mac >> 40) & 0xFF));

            String user = get_mqtt_user();
            String pass = get_mqtt_pass();
            bool ok = false;
            if (user.length() > 0) {
                ok = s_mqttClient.connect(client_id, user.c_str(), pass.c_str());
            } else {
                ok = s_mqttClient.connect(client_id);
            }

            if (ok) {
                Serial.printf("[MQTT Task] Connected (client_id=%s)\n", client_id);
                String cmd_topic    = String("w/") + get_station_name() + "/down/cmd";
                String config_topic = String("w/") + get_station_name() + "/down/config";
                s_mqttClient.subscribe(cmd_topic.c_str());
                s_mqttClient.subscribe(config_topic.c_str());

                String ack_topic = String("w/") + get_station_name() + "/up/ack";
                char boot_msg[128];
                snprintf(boot_msg, sizeof(boot_msg),
                         "{\"from\":\"station\",\"event\":\"online\",\"status\":\"ready\",\"name\":\"%s\"}",
                         get_station_name().c_str());
                s_mqttClient.publish(ack_topic.c_str(), boot_msg);
            } else {
                Serial.printf("[MQTT Task] Connect failed, state=%d\n", s_mqttClient.state());
                s_resolved_broker_ip = IPAddress(0, 0, 0, 0);
                s_espClient.stop();
            }
        }
    }

    s_mqtt_connecting = false;
    vTaskDelete(NULL);
}

void wifi_mqtt_on_config_params(ConfigParamsCallback cb) {
    s_config_cb = cb;
}

void wifi_mqtt_init() {
    if (s_mqttMutex == NULL) {
        s_mqttMutex = xSemaphoreCreateMutex();
    }

    s_mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    s_mqttClient.setCallback(mqtt_callback);

    String target_ssid = get_sta_ssid();
    String target_pass = get_sta_password();
    Serial.printf("\n[WiFi] Connecting to SSID: \"%s\"\n", target_ssid.c_str());

    WiFi.mode(WIFI_AP_STA);
    WiFi.setAutoReconnect(false);
    WiFi.begin(target_ssid.c_str(), target_pass.c_str());

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[WiFi] Connected. IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n[WiFi] Connect failed. Will retry in background.");
    }

    IPAddress brokerIP = resolve_broker_ip();
    int port = get_mqtt_port();
    if (brokerIP[0] != 0) {
        s_resolved_broker_ip = brokerIP;
        s_last_dns_resolve_ms = millis();
        s_mqttClient.setServer(brokerIP, port);
    } else {
        s_mqttClient.setServer(get_mqtt_broker().c_str(), port);
    }
}

void wifi_mqtt_loop(unsigned long current_time) {
    if (s_pending_restart.load()) {
        app_all_heaters_off();
        digitalWrite(MOTOR_IN1_CH0, LOW); digitalWrite(MOTOR_IN2_CH0, LOW);
        digitalWrite(MOTOR_IN1_CH1, LOW); digitalWrite(MOTOR_IN2_CH1, LOW);
        digitalWrite(MOTOR_IN1_CH2, LOW); digitalWrite(MOTOR_IN2_CH2, LOW);
        delay(300);
        ESP.restart();
    }

    if (WiFi.status() != WL_CONNECTED) {
        uint8_t shift = s_wifi_fail_count < WIFI_RECONNECT_BACKOFF_MAX_SHIFT
                        ? s_wifi_fail_count : WIFI_RECONNECT_BACKOFF_MAX_SHIFT;
        unsigned long interval = WIFI_RECONNECT_BASE_MS << shift;
        if (current_time - s_last_wifi_reconnect_attempt >= interval) {
            s_last_wifi_reconnect_attempt = current_time;
            s_wifi_fail_count++;
            Serial.printf("[WiFi] Disconnected. Reconnecting (fail=%u, next in %lus)...\n",
                          s_wifi_fail_count, interval / 1000UL);
            WiFi.begin(get_sta_ssid().c_str(), get_sta_password().c_str());
        }
        return;
    } else {
        s_last_wifi_reconnect_attempt = current_time;
        s_wifi_fail_count = 0;
    }

    if (s_mqtt_connecting) return;

    bool connected = false;
    {
        MqttLock lock(s_mqttMutex);
        if (lock.locked()) connected = s_mqttClient.connected();
    }

    if (!connected) {
        if (current_time - s_last_mqtt_reconnect_attempt >= MQTT_RECONNECT_INTERVAL_MS) {
            s_last_mqtt_reconnect_attempt = current_time;
            s_mqtt_connecting = true;
            if (xTaskCreate(mqtt_connect_task, "mqtt_async_conn", 8192, NULL, 1, NULL) != pdPASS) {
                s_mqtt_connecting = false;
            }
        }
    } else {
        MqttLock lock(s_mqttMutex);
        if (lock.locked()) s_mqttClient.loop();
    }
}

void wifi_mqtt_request_reconnect() {
    s_resolved_broker_ip = IPAddress(0, 0, 0, 0);
    s_last_dns_resolve_ms = 0;
    s_last_mqtt_reconnect_attempt = 0;
    MqttLock lock(s_mqttMutex);
    if (lock.locked() && s_mqttClient.connected()) {
        s_mqttClient.disconnect();
    }
}

static inline float round2(float v) { return roundf(v * 100.0f) / 100.0f; }
static inline float round3(float v) { return roundf(v * 1000.0f) / 1000.0f; }

bool mqtt_publish_thermal(const SensorDataCache* channels,
                          float bus_v5,
                          bool bus_v5_ok,
                          uint8_t active_ch,
                          bool calibrating) {
    if (!s_mqtt_send_enabled || s_mqtt_connecting || !channels) return false;

    MqttLock lock(s_mqttMutex);
    if (!lock.locked() || !s_mqttClient.connected()) return false;

    StaticJsonDocument<1536> doc;
    doc["ver"]         = MQTT_PROTOCOL_VERSION;
    doc["name"]        = get_station_name();
    doc["bus_v5"]      = round2(bus_v5);
    doc["bus_v5_ok"]   = bus_v5_ok;
    doc["active_ch"]   = active_ch;
    doc["calibrating"] = calibrating;

    JsonArray arr = doc.createNestedArray("channels");
    for (int i = 0; i < SENSOR_COUNT; i++) {
        const SensorDataCache& c = channels[i];
        JsonObject ch = arr.createNestedObject();
        ch["ch"] = i + 1;
        if (isnan(c.t_now) || isinf(c.t_now)) ch["t_now"] = nullptr;
        else                                   ch["t_now"] = round2(c.t_now);
        ch["heating"]      = c.heating;
        if (c.calibrated)  ch["cool_ratio"] = round3(c.cool_ratio);
        else               ch["cool_ratio"] = nullptr;
        ch["state"]        = c.state;
        ch["probe_type"]   = c.probe_type;
        ch["online"]       = c.online;
        if (isnan(c.t0) || isinf(c.t0))         ch["t0"]     = nullptr;
        else                                    ch["t0"]     = round2(c.t0);
        if (isnan(c.t_peak) || isinf(c.t_peak))   ch["t_peak"]  = nullptr;
        else                                      ch["t_peak"]  = round2(c.t_peak);
        if (isnan(c.t_start) || isinf(c.t_start)) ch["t_start"] = nullptr;
        else                                      ch["t_start"] = round2(c.t_start);
        if (isnan(c.t_mid) || isinf(c.t_mid))     ch["t_mid"]   = nullptr;
        else                                      ch["t_mid"]   = round2(c.t_mid);
        if (isnan(c.t_end) || isinf(c.t_end))     ch["t_end"]   = nullptr;
        else                                      ch["t_end"]   = round2(c.t_end);
        ch["cycle_id"]     = c.cycle_id;
        ch["delta_t"]      = round2(c.delta_t);
        ch["drop_mid"]     = round2(c.dropMid);
        ch["drop_end"]     = round2(c.dropEnd);
        ch["ratio_liquid"] = round2(c.ratio_liquid);
        ch["ratio_empty"]  = round2(c.ratio_empty);
    }

    char json_buf[MQTT_BUFFER_SIZE];
    size_t n = serializeJson(doc, json_buf, sizeof(json_buf));
    if (n == 0 || n >= sizeof(json_buf)) {
        Serial.println("[MQTT ERR] Thermal v2 JSON serialization overflow");
        return false;
    }

    String sensor_topic = String("w/") + get_station_name() + "/up/sensor";
    return s_mqttClient.publish(sensor_topic.c_str(), json_buf);
}

bool mqtt_publish_status(const char* jsonPayload) {
    if (!jsonPayload || s_mqtt_connecting) return false;
    MqttLock lock(s_mqttMutex);
    if (!lock.locked() || !s_mqttClient.connected()) return false;
    String topic = String("w/") + get_station_name() + "/up/status";
    return s_mqttClient.publish(topic.c_str(), (const uint8_t*)jsonPayload, strlen(jsonPayload));
}

bool mqtt_publish_photo_take(const String& targetStation, int channel) {
    if (s_mqtt_connecting) return false;
    MqttLock lock(s_mqttMutex);
    if (!lock.locked() || !s_mqttClient.connected()) return false;
    char cmd_id[24];
    snprintf(cmd_id, sizeof(cmd_id), "p_%lu", millis());
    char payload[160];
    snprintf(payload, sizeof(payload),
             "{\"target\":\"camera\",\"action\":\"photo_take\",\"ch\":%d,\"cmd_id\":\"%s\"}",
             channel, cmd_id);
    String cmdTopic = String("w/") + targetStation + "/down/cmd";
    return s_mqttClient.publish(cmdTopic.c_str(), (const uint8_t*)payload, (unsigned int)strlen(payload));
}

bool mqtt_is_connected() {
    if (s_mqtt_connecting) return false;
    MqttLock lock(s_mqttMutex);
    return lock.locked() && s_mqttClient.connected();
}

bool wifi_is_connected() {
    return WiFi.status() == WL_CONNECTED;
}
