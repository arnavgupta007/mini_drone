#include "SensorFusion.h"
#include <math.h>

SensorFusion::SensorFusion() : firstUpdate(true) {
    orient = {0.0f, 0.0f, 0.0f};
}

void SensorFusion::reset() {
    orient = {0.0f, 0.0f, 0.0f};
    firstUpdate = true;
}

void SensorFusion::update(float ax, float ay, float az,
                           float gx, float gy, float gz,
                           float dt) {
    // ── Accelerometer angle calculation ──────────────────────────────────────
    // atan2 gives a stable angle even near ±90° — avoids the instability of
    // plain atan near vertical orientation.
    //
    // Roll:  rotation around X axis — sensitive to ay, az
    // Pitch: rotation around Y axis — sensitive to ax, az
    //
    // We normalise to handle cases where |az| < 1g (mild acceleration noise).
    float accelRoll  = atan2f(ay, az) * RAD_TO_DEG;
    float accelPitch = atan2f(-ax, sqrtf(ay*ay + az*az)) * RAD_TO_DEG;

    if (firstUpdate) {
        // Bootstrap angles from accelerometer on first sample
        orient.roll  = accelRoll;
        orient.pitch = accelPitch;
        orient.yaw   = 0.0f;
        firstUpdate  = false;
        return;
    }

    // ── Complementary filter blend ───────────────────────────────────────────
    // Gyro integration provides short-term accuracy.
    // Accel correction prevents long-term gyro drift.
    orient.roll  = CF_ALPHA * (orient.roll  + gx * dt) + (1.0f - CF_ALPHA) * accelRoll;
    orient.pitch = CF_ALPHA * (orient.pitch + gy * dt) + (1.0f - CF_ALPHA) * accelPitch;

    // Yaw from gyro only — no magnetometer in this milestone
    orient.yaw  += gz * dt;

    // Wrap yaw to ±180°
    if (orient.yaw >  180.0f) orient.yaw -= 360.0f;
    if (orient.yaw < -180.0f) orient.yaw += 360.0f;
}