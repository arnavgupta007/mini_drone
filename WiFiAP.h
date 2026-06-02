#pragma once

// ── WiFi Access Point configuration ──────────────────────────────────────────
#define AP_SSID          "DroneController"
#define AP_PASSWORD      ""              // open network — no password
#define AP_CHANNEL       6              // WiFi channel (1-13)
#define AP_MAX_CLIENTS   2              // max simultaneous connections
#define AP_IP            "192.168.4.1"  // default ESP32 AP gateway IP

// ── Web server port ───────────────────────────────────────────────────────────
#define HTTP_PORT        80

// ── Task priorities and core assignments ─────────────────────────────────────
// ESP32 is dual-core. We pin IMU to Core 0, WiFi/HTTP to Core 1.
// FreeRTOS idle task runs on Core 0 at priority 0 — stay above it.
#define IMU_TASK_CORE       0
#define IMU_TASK_PRIORITY   5
#define IMU_TASK_STACK      4096

#define WIFI_TASK_CORE      1
#define WIFI_TASK_PRIORITY  4
#define WIFI_TASK_STACK     8192