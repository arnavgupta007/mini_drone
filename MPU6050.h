#pragma once
#include <Arduino.h>
#include <Wire.h>

// ── Register map ──────────────────────────────────────────────────────────────
#define MPU6050_ADDR        0x68   // AD0 pin pulled LOW
#define REG_PWR_MGMT_1      0x6B
#define REG_SMPLRT_DIV      0x19
#define REG_CONFIG          0x1A
#define REG_GYRO_CONFIG     0x1B
#define REG_ACCEL_CONFIG    0x1C
#define REG_ACCEL_XOUT_H    0x3B   // 6 bytes: AX_H AX_L AY_H AY_L AZ_H AZ_L
#define REG_TEMP_OUT_H      0x41   // 2 bytes
#define REG_GYRO_XOUT_H     0x43   // 6 bytes: GX_H GX_L GY_H GY_L GZ_H GZ_L
#define REG_WHO_AM_I        0x75

// ── Scale constants ───────────────────────────────────────────────────────────
// Accelerometer: ±2g  →  LSB/g = 16384
// Gyroscope:     ±250 °/s  →  LSB/(°/s) = 131
#define ACCEL_SCALE_FACTOR  16384.0f
#define GYRO_SCALE_FACTOR   131.0f

// ── Calibration sample count ──────────────────────────────────────────────────
#define CALIBRATION_SAMPLES 2000

// ── Raw sensor data structure ─────────────────────────────────────────────────
struct RawIMU {
    int16_t ax, ay, az;   // raw accelerometer counts
    int16_t gx, gy, gz;   // raw gyroscope counts
    int16_t temp;          // raw temperature counts
};

// ── Scaled (SI-unit) data structure ──────────────────────────────────────────
struct ScaledIMU {
    float ax, ay, az;     // acceleration in g
    float gx, gy, gz;     // angular rate in °/s
    float tempC;           // temperature in °C
};

class MPU6050 {
public:
    // Initialise: reset, configure, verify WHO_AM_I
    bool begin();

    // Blocking gyro calibration — keep drone still for ~2 seconds
    void calibrateGyro();

    // Read raw registers into RawIMU struct
    bool readRaw(RawIMU &out);

    // Read and scale into SI units, applying gyro offsets
    bool readScaled(ScaledIMU &out);

    // Apply DLPF (digital low-pass filter) bandwidth (0–6)
    // 0=260Hz, 1=184Hz, 2=94Hz, 3=44Hz, 4=21Hz, 5=10Hz, 6=5Hz
    void setDLPF(uint8_t bandwidth);

    // Gyro offsets determined during calibration
    float gyroOffsetX = 0.0f;
    float gyroOffsetY = 0.0f;
    float gyroOffsetZ = 0.0f;

private:
    void writeReg(uint8_t reg, uint8_t val);
    uint8_t readReg(uint8_t reg);
    bool readBurst(uint8_t reg, uint8_t *buf, uint8_t len);
};