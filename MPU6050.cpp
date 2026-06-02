#include "MPU6050.h"

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

void MPU6050::writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

uint8_t MPU6050::readReg(uint8_t reg) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(reg);
    Wire.endTransmission(false);           // repeated start
    Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
}

bool MPU6050::readBurst(uint8_t reg, uint8_t *buf, uint8_t len) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    Wire.requestFrom((uint8_t)MPU6050_ADDR, len);
    if (Wire.available() < len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Initialisation
// ─────────────────────────────────────────────────────────────────────────────

bool MPU6050::begin() {
    // Verify chip identity
    uint8_t whoAmI = readReg(REG_WHO_AM_I);
    if (whoAmI != 0x68) {
        Serial.printf("[MPU6050] WHO_AM_I = 0x%02X, expected 0x68 — check wiring!\n", whoAmI);
        return false;
    }
    Serial.printf("[MPU6050] WHO_AM_I = 0x%02X ✓\n", whoAmI);

    // Wake device (clear sleep bit), use internal 8 MHz oscillator
    writeReg(REG_PWR_MGMT_1, 0x00);
    delay(100);

    // Use PLL with X-axis gyro reference — more stable than internal oscillator
    writeReg(REG_PWR_MGMT_1, 0x01);
    delay(10);

    // Sample rate divider: SMPLRT_DIV = 7 → sample rate = 1000 / (1+7) = 125 Hz
    writeReg(REG_SMPLRT_DIV, 0x07);

    // DLPF: bandwidth ~44 Hz, gyro delay ~4.9 ms — good balance for a quadcopter
    setDLPF(3);

    // Gyro full-scale range: ±250 °/s (bits[4:3] = 00)
    writeReg(REG_GYRO_CONFIG, 0x00);

    // Accel full-scale range: ±2g (bits[4:3] = 00)
    writeReg(REG_ACCEL_CONFIG, 0x00);

    Serial.println("[MPU6050] Configured: ±250°/s gyro, ±2g accel, DLPF=44Hz");
    return true;
}

void MPU6050::setDLPF(uint8_t bandwidth) {
    bandwidth &= 0x07;
    writeReg(REG_CONFIG, bandwidth);
}

// ─────────────────────────────────────────────────────────────────────────────
// Calibration: average CALIBRATION_SAMPLES gyro readings at rest
// ─────────────────────────────────────────────────────────────────────────────

void MPU6050::calibrateGyro() {
    Serial.println("[MPU6050] Gyro calibration — keep drone STILL for 2 seconds...");
    delay(500);  // let any vibrations settle

    double sumX = 0, sumY = 0, sumZ = 0;
    RawIMU raw;

    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
        readRaw(raw);
        sumX += raw.gx;
        sumY += raw.gy;
        sumZ += raw.gz;
        delayMicroseconds(1000);  // 1 kHz sample rate during cal
    }

    gyroOffsetX = (float)(sumX / CALIBRATION_SAMPLES);
    gyroOffsetY = (float)(sumY / CALIBRATION_SAMPLES);
    gyroOffsetZ = (float)(sumZ / CALIBRATION_SAMPLES);

    Serial.printf("[MPU6050] Gyro offsets — X: %.2f  Y: %.2f  Z: %.2f (raw counts)\n",
                  gyroOffsetX, gyroOffsetY, gyroOffsetZ);
    Serial.println("[MPU6050] Calibration complete ✓");
}

// ─────────────────────────────────────────────────────────────────────────────
// Read raw 16-bit sensor values using burst read
// ─────────────────────────────────────────────────────────────────────────────

bool MPU6050::readRaw(RawIMU &out) {
    // Burst-read 14 bytes: ACCEL(6) + TEMP(2) + GYRO(6)
    uint8_t buf[14];
    if (!readBurst(REG_ACCEL_XOUT_H, buf, 14)) return false;

    out.ax   = (int16_t)(buf[0]  << 8 | buf[1]);
    out.ay   = (int16_t)(buf[2]  << 8 | buf[3]);
    out.az   = (int16_t)(buf[4]  << 8 | buf[5]);
    out.temp = (int16_t)(buf[6]  << 8 | buf[7]);
    out.gx   = (int16_t)(buf[8]  << 8 | buf[9]);
    out.gy   = (int16_t)(buf[10] << 8 | buf[11]);
    out.gz   = (int16_t)(buf[12] << 8 | buf[13]);

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Read and scale to physical units; subtract gyro offsets
// ─────────────────────────────────────────────────────────────────────────────

bool MPU6050::readScaled(ScaledIMU &out) {
    RawIMU raw;
    if (!readRaw(raw)) return false;

    out.ax = (float)raw.ax / ACCEL_SCALE_FACTOR;
    out.ay = (float)raw.ay / ACCEL_SCALE_FACTOR;
    out.az = (float)raw.az / ACCEL_SCALE_FACTOR;

    // Subtract calibration offsets before scaling
    out.gx = (float)(raw.gx - (int16_t)gyroOffsetX) / GYRO_SCALE_FACTOR;
    out.gy = (float)(raw.gy - (int16_t)gyroOffsetY) / GYRO_SCALE_FACTOR;
    out.gz = (float)(raw.gz - (int16_t)gyroOffsetZ) / GYRO_SCALE_FACTOR;

    // Temperature: datasheet formula
    out.tempC = (float)raw.temp / 340.0f + 36.53f;

    return true;
}