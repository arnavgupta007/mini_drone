// ═════════════════════════════════════════════════════════════════════════════
// DroneM4_WebSocket.ino  (fixed — v2)
// Milestone 4: WebSocket real-time control
// Fix: failsafe timeout 2000ms, keepalive from phone, mutex-protected state
// ═════════════════════════════════════════════════════════════════════════════

#include <Wire.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncWebSocket.h>
#include <ArduinoJson.h>
#include "WiFiAP.h"
#include "MPU6050.h"
#include "SensorFusion.h"
#include "WebUI.h"

// ── Pins ──────────────────────────────────────────────────────────────────────
#define PIN_I2C_SDA  21
#define PIN_I2C_SCL  22
#define LED_BUILTIN  2

// ── Timing ────────────────────────────────────────────────────────────────────
#define IMU_FREQ_HZ      100
#define IMU_PERIOD_US    (1000000 / IMU_FREQ_HZ)
#define TELEM_PERIOD_MS  50     // push telemetry at 20 Hz

// ── Failsafe ──────────────────────────────────────────────────────────────────
// Disarm if no CTRL packet received within this window.
// 2000ms gives the phone time between keepalive packets (sent every 200ms).
#define FAILSAFE_TIMEOUT_MS  2000

// ── Telemetry struct ──────────────────────────────────────────────────────────
struct TelemData {
    float roll, pitch, yaw;
    float ax, ay, az;
    float tempC;
};

// ── Control struct ────────────────────────────────────────────────────────────
struct CtrlData {
    bool     armed;
    int      throttle;     // 0-100
    int      rollCmd;      // -100 to 100
    int      pitchCmd;
    int      yawCmd;
    uint32_t lastCtrlMs;   // millis() of last CTRL packet received
};

// ── Shared state + mutexes ────────────────────────────────────────────────────
static TelemData         g_telem   = {};
static CtrlData          g_ctrl    = {};
static SemaphoreHandle_t g_telemMx = nullptr;
static SemaphoreHandle_t g_ctrlMx  = nullptr;

// ── Sensor objects ────────────────────────────────────────────────────────────
static MPU6050      imu;
static SensorFusion fusion;

// ── Active WebSocket client ───────────────────────────────────────────────────
static uint32_t g_wsClientId = 0;

// ── Server objects ────────────────────────────────────────────────────────────
AsyncWebServer server(HTTP_PORT);
AsyncWebSocket wsServer("/ws");

// ─────────────────────────────────────────────────────────────────────────────
// Send a text frame to the active client (safe to call from Core 1 tasks)
// ─────────────────────────────────────────────────────────────────────────────
void wsSendStr(const char *json) {
    if (g_wsClientId == 0) return;
    AsyncWebSocketClient *c = wsServer.client(g_wsClientId);
    if (c && c->status() == WS_CONNECTED) c->text(json);
}

// ─────────────────────────────────────────────────────────────────────────────
// WebSocket event handler (runs on Core 1 inside async callback)
// ─────────────────────────────────────────────────────────────────────────────
void onWsEvent(AsyncWebSocket *srv,
               AsyncWebSocketClient *client,
               AwsEventType type,
               void *arg, uint8_t *data, size_t len) {

    if (type == WS_EVT_CONNECT) {
        // Kick any stale client
        if (g_wsClientId != 0) {
            AsyncWebSocketClient *old = wsServer.client(g_wsClientId);
            if (old) old->close();
        }
        g_wsClientId = client->id();
        Serial.printf("[WS] Connected  id=%u  IP=%s\n",
                      client->id(),
                      client->remoteIP().toString().c_str());

    } else if (type == WS_EVT_DISCONNECT) {
        Serial.printf("[WS] Disconnected  id=%u\n", client->id());
        if (client->id() == g_wsClientId) {
            g_wsClientId = 0;
            // Auto-disarm on disconnect
            if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(10)) == pdTRUE) {
                if (g_ctrl.armed) {
                    g_ctrl.armed    = false;
                    g_ctrl.throttle = 0;
                    g_ctrl.rollCmd  = g_ctrl.pitchCmd = g_ctrl.yawCmd = 0;
                    Serial.println("[FAILSAFE] WS disconnected — auto-disarmed");
                }
                xSemaphoreGive(g_ctrlMx);
            }
        }

    } else if (type == WS_EVT_DATA) {
        AwsFrameInfo *info = (AwsFrameInfo *)arg;
        // Only handle complete, unfragmented text frames
        if (!info->final || info->index != 0 || info->len != len) return;
        if (info->opcode != WS_TEXT) return;

        StaticJsonDocument<128> doc;
        if (deserializeJson(doc, data, len) != DeserializationError::Ok) return;
        const char *t = doc["type"] | "";

        // ── PING ─────────────────────────────────────────────────────────────
        if (strcmp(t, "PING") == 0) {
            wsSendStr("{\"type\":\"PONG\"}");

        // ── ARM ──────────────────────────────────────────────────────────────
        } else if (strcmp(t, "ARM") == 0) {
            if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(10)) == pdTRUE) {
                if (g_ctrl.throttle > 5) {
                    xSemaphoreGive(g_ctrlMx);
                    wsSendStr("{\"type\":\"ERR\",\"msg\":\"Lower throttle to 0 before arming\"}");
                    return;
                }
                g_ctrl.armed      = true;
                g_ctrl.lastCtrlMs = millis();   // reset failsafe timer at ARM
                xSemaphoreGive(g_ctrlMx);
            }
            wsSendStr("{\"type\":\"ACK_ARM\"}");
            Serial.println("[CMD] *** ARMED ***");

        // ── DISARM ───────────────────────────────────────────────────────────
        } else if (strcmp(t, "DISARM") == 0) {
            if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(10)) == pdTRUE) {
                g_ctrl.armed    = false;
                g_ctrl.throttle = 0;
                g_ctrl.rollCmd  = g_ctrl.pitchCmd = g_ctrl.yawCmd = 0;
                xSemaphoreGive(g_ctrlMx);
            }
            wsSendStr("{\"type\":\"ACK_DISARM\"}");
            Serial.println("[CMD] *** DISARMED ***");

        // ── CTRL ─────────────────────────────────────────────────────────────
        } else if (strcmp(t, "CTRL") == 0) {
            if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(10)) == pdTRUE) {
                if (g_ctrl.armed) {
                    g_ctrl.throttle   = constrain((int)(doc["thr"]   | 0), 0,    100);
                    g_ctrl.rollCmd    = constrain((int)(doc["roll"]  | 0), -100, 100);
                    g_ctrl.pitchCmd   = constrain((int)(doc["pitch"] | 0), -100, 100);
                    g_ctrl.yawCmd     = constrain((int)(doc["yaw"]   | 0), -100, 100);
                    g_ctrl.lastCtrlMs = millis();  // ← reset failsafe timer
                }
                xSemaphoreGive(g_ctrlMx);
            }
            // No ACK for CTRL — high frequency, don't flood WS back-channel
        }
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// Core 0 — IMU task (100 Hz)
// ═════════════════════════════════════════════════════════════════════════════
void imuTask(void *) {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);

    if (!imu.begin()) {
        Serial.println("[IMU] FATAL: MPU6050 not found");
        vTaskDelete(nullptr); return;
    }
    imu.calibrateGyro();
    Serial.println("[IMU] Running on Core 0 — 100 Hz");

    uint32_t lastUs = micros(), timerUs = micros();

    while (true) {
        uint32_t now = micros();
        float dt = constrain((float)(now - lastUs) * 1e-6f, 0.001f, 0.1f);
        lastUs = now;

        ScaledIMU s;
        if (imu.readScaled(s)) {
            fusion.update(s.ax, s.ay, s.az, s.gx, s.gy, s.gz, dt);
            const Orientation &o = fusion.getOrientation();
            if (xSemaphoreTake(g_telemMx, pdMS_TO_TICKS(2)) == pdTRUE) {
                g_telem = { o.roll, o.pitch, o.yaw,
                            s.ax, s.ay, s.az, s.tempC };
                xSemaphoreGive(g_telemMx);
            }
        }

        // ── Failsafe check every loop ─────────────────────────────────────
        if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(2)) == pdTRUE) {
            if (g_ctrl.armed &&
               (millis() - g_ctrl.lastCtrlMs) > FAILSAFE_TIMEOUT_MS) {
                g_ctrl.armed    = false;
                g_ctrl.throttle = 0;
                g_ctrl.rollCmd  = g_ctrl.pitchCmd = g_ctrl.yawCmd = 0;
                Serial.println("[FAILSAFE] No CTRL packet — auto-disarmed");
            }
            xSemaphoreGive(g_ctrlMx);
        }

        timerUs += IMU_PERIOD_US;
        int64_t wait = (int64_t)timerUs - (int64_t)micros();
        if (wait > 0) delayMicroseconds((uint32_t)wait);
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// Core 1 — Telemetry push task (20 Hz)
// ═════════════════════════════════════════════════════════════════════════════
void telemTask(void *) {
    char json[200];
    uint32_t last = millis();

    while (true) {
        if ((millis() - last) >= TELEM_PERIOD_MS) {
            last = millis();
            if (g_wsClientId == 0) { vTaskDelay(1); continue; }

            TelemData td = {};
            bool armed = false; int thr = 0;

            if (xSemaphoreTake(g_telemMx, pdMS_TO_TICKS(5)) == pdTRUE) {
                td = g_telem; xSemaphoreGive(g_telemMx);
            }
            if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(5)) == pdTRUE) {
                armed = g_ctrl.armed; thr = g_ctrl.throttle;
                xSemaphoreGive(g_ctrlMx);
            }

            snprintf(json, sizeof(json),
                "{\"type\":\"TELEM\","
                "\"roll\":%.2f,\"pitch\":%.2f,\"yaw\":%.2f,"
                "\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,"
                "\"temp\":%.1f,\"armed\":%s,\"thr\":%d}",
                td.roll, td.pitch, td.yaw,
                td.ax, td.ay, td.az,
                td.tempC, armed?"true":"false", thr);

            wsSendStr(json);
            wsServer.cleanupClients();
        }
        vTaskDelay(1);
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// setup()
// ═════════════════════════════════════════════════════════════════════════════
void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    delay(500);

    Serial.println("\n╔══════════════════════════════════╗");
    Serial.println("║  ESP32 Quadcopter — Milestone 4  ║");
    Serial.println("║  WebSocket Control  (v2 fixed)    ║");
    Serial.println("╚══════════════════════════════════╝\n");

    g_telemMx = xSemaphoreCreateMutex();
    g_ctrlMx  = xSemaphoreCreateMutex();

    g_ctrl.lastCtrlMs = millis();

    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CLIENTS);
    Serial.printf("[WiFi] SSID: \"%s\"  IP: %s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());

    wsServer.onEvent(onWsEvent);
    server.addHandler(&wsServer);

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
        req->send_P(200, "text/html", DASHBOARD_HTML);
    });
    server.onNotFound([](AsyncWebServerRequest *req) {
        req->send(404, "text/plain", "Not found");
    });
    server.begin();
    Serial.println("[HTTP] Started — ws://192.168.4.1/ws\n");

    xTaskCreatePinnedToCore(imuTask,   "IMU",   4096, nullptr, 5, nullptr, 0);
    xTaskCreatePinnedToCore(telemTask, "TELEM", 4096, nullptr, 4, nullptr, 1);

    Serial.println("[READY] Connect to DroneController → open 192.168.4.1");
}

// ═════════════════════════════════════════════════════════════════════════════
// loop() — diagnostics only
// ═════════════════════════════════════════════════════════════════════════════
void loop() {
    static uint32_t last = 0;
    if (millis() - last > 3000) {
        last = millis();
        bool armed; int thr, r, p, y; float roll, pitch;
        if (xSemaphoreTake(g_ctrlMx, pdMS_TO_TICKS(10)) == pdTRUE) {
            armed=g_ctrl.armed; thr=g_ctrl.throttle;
            r=g_ctrl.rollCmd;   p=g_ctrl.pitchCmd; y=g_ctrl.yawCmd;
            xSemaphoreGive(g_ctrlMx);
        }
        if (xSemaphoreTake(g_telemMx, pdMS_TO_TICKS(10)) == pdTRUE) {
            roll=g_telem.roll; pitch=g_telem.pitch;
            xSemaphoreGive(g_telemMx);
        }
        Serial.printf("[STATE] Armed:%-3s Thr:%3d  R:%4d P:%4d Y:%4d"
                      "  |  IMU Roll:%6.1f  Pitch:%6.1f  WS:%u\n",
                      armed?"YES":"NO", thr, r, p, y,
                      roll, pitch, wsServer.count());
    }

    // Blink: 1 Hz disarmed, 5 Hz armed
    static uint32_t bl = 0;
    uint32_t blink;
    { bool a; if(xSemaphoreTake(g_ctrlMx,5)==pdTRUE){a=g_ctrl.armed;xSemaphoreGive(g_ctrlMx);}else a=false;
      blink = a ? 100 : 1000; }
    if (millis()-bl > blink) { bl=millis(); digitalWrite(LED_BUILTIN,!digitalRead(LED_BUILTIN)); }

    delay(10);
}
