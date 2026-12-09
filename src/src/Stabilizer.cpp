#include "Stabilizer.h"

#include <Arduino.h>

#include "ApplicationContext.h"

void Stabilizer::begin() const {
    const byte status = mpu6050.begin();

    Serial.print("MPU status: ");
    Serial.println(status);

    if (status != 0) {
        Serial.println("Can not initialize MPU");
        while (true) delay(100);
    }

    servo_roll_pos = 90;
    servo_pitch_pos = 90;

    servo_roll.setPeriodHertz(50);
    servo_pitch.setPeriodHertz(50);

    servo_roll.attach(SERVO_ROLL_PIN, 500, 2400);
    servo_pitch.attach(SERVO_PITCH_PIN, 500, 2400);

    servo_roll.write(static_cast<int>(90 + SERVO_ROLL_OFFSET));
    servo_pitch.write(static_cast<int>(90 + SERVO_PITCH_OFFSET));

    reset_calibration();
}

void Stabilizer::stabilize() const {
    float error_roll = mpu6050.getAngleX();
    float error_pitch = mpu6050.getAngleY();

    float gyro_rate_roll = mpu6050.getGyroX();
    float gyro_rate_pitch = mpu6050.getGyroY();

    if (abs(error_roll) < DEADBAND_ROLL) {
        error_roll = 0;
        gyro_rate_roll = 0;
    } else {
        float delta_roll = - (error_roll * KP_ROLL) - (gyro_rate_roll * KD_ROLL);
        delta_roll = constrain(delta_roll, -4.0, 4.0);
        servo_roll_pos = constrain(servo_roll_pos + delta_roll, 20.0, 160.0);
    }

    if (abs(error_pitch) < DEADBAND_PITCH) {
        error_pitch = 0;
        gyro_rate_pitch = 0;
    } else {
        float delta_pitch = -(error_pitch * KP_PITCH) - (gyro_rate_pitch * KD_PITCH);
        delta_pitch = constrain(delta_pitch, -4.0, 4.0);
        servo_pitch_pos = constrain(servo_pitch_pos + delta_pitch, 20.0, 160.0);
    }

    // const int us_roll  = map(static_cast<long>((servo_roll_pos + SERVO_ROLL_OFFSET) * 100),   0, 18000, 500, 2400);
    // const int us_pitch = map(static_cast<long>((servo_pitch_pos + SERVO_PITCH_OFFSET) * 100), 0, 18000, 500, 2400);
    // servo_roll.writeMicroseconds(us_roll);
    // servo_pitch.writeMicroseconds(us_pitch);

    this->write_servo_positions();
}

void Stabilizer::set_manual(const float roll, const float pitch) const {
    servo_roll_pos = constrain(90.0f + roll, 20.0f, 160.0f);
    servo_pitch_pos = constrain(90.0f + pitch, 20.0f, 160.0f);

    this->write_servo_positions();
}

void Stabilizer::write_servo_positions() const {
    servo_roll.write(static_cast<int>(servo_roll_pos + SERVO_ROLL_OFFSET));
    servo_pitch.write(static_cast<int>(servo_pitch_pos + SERVO_PITCH_OFFSET));
}

void Stabilizer::reset_calibration() {
    mpu6050.setAccOffsets(0.03, 0.03, 0.0);
    mpu6050.setGyroOffsets(2.37, 3.86, 0.0);
}

void Stabilizer::calibrate() {
    mpu6050.calcOffsets(true, true);
}
