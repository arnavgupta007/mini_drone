#pragma once
#include <Arduino.h>

// ─────────────────────────────────────────────────────────────────────────────
// Complementary Filter
//
// Blends gyroscope integration (fast, no drift correction) with accelerometer
// angle (slow, drift-immune) using a high-pass / low-pass mix:
//
//   angle = α × (angle + gyro_rate × dt) + (1-α) × accel_angle
//
// α = 0.98 means 98% trust in the gyro each sample, 2% correction from accel.
// This suits 100 Hz update rates. At lower rates, reduce α toward 0.95.
// ─────────────────────────────────────────────────────────────────────────────

#define CF_ALPHA   0.98f    // complementary filter blend coefficient
#define RAD_TO_DEG 57.2957795131f

struct Orientation {
    float roll;   // degrees, positive = right wing down
    float pitch;  // degrees, positive = nose up
    // Yaw from complementary filter is heading, NOT absolute (gyro drift)
    float yaw;    // degrees, relative heading only
};

class SensorFusion {
public:
    SensorFusion();

    // Call with scaled IMU data and the time since last call in seconds.
    // Returns updated orientation estimate.
    void update(float ax, float ay, float az,
                float gx, float gy, float gz,
                float dt);

    const Orientation& getOrientation() const { return orient; }

    // Reset angles (e.g. on ARM)
    void reset();

private:
    Orientation orient;
    bool firstUpdate;
};