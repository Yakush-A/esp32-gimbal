#include <Arduino.h>
#include <Wire.h>

#include <ESP32Servo.h>
#include "MPU6050_light.h"

constexpr int SERVO_ROLL_PIN = 26;
constexpr int SERVO_PITCH_PIN = 27;

static Servo servo_roll;
static Servo servo_pitch;

constexpr auto SERVO_ROLL_OFFSET = -3.0;
constexpr auto SERVO_PITCH_OFFSET = 8.0;

constexpr auto START_POS = 90;

float servo_roll_pos = START_POS;
float servo_pitch_pos = START_POS;


MPU6050 mpu6050(Wire);
unsigned long timer{};

constexpr float DEADBAND_ROLL = 0.5;
constexpr float DEADBAND_PITCH = 1.0;

constexpr float KP_ROLL = 0.12;
constexpr float KD_ROLL = 0.008;

constexpr float KP_PITCH = 0.15;
constexpr float KD_PITCH = 0.008;

void setup() {
    Serial.begin(115200);
    Wire.begin(21, 22);

    byte status = mpu6050.begin();

    Serial.print("MPU status: ");
    Serial.print(status);
    while (status != 0) {}

    delay(1000);

    mpu6050.setAccOffsets(0.03, 0.03, 0.0);
    mpu6050.setGyroOffsets(2.37, 3.86, 0.0);

    mpu6050.update();

    servo_roll.setPeriodHertz(50);
    servo_pitch.setPeriodHertz(50);


    servo_roll.attach(SERVO_ROLL_PIN, 500, 2400);
    servo_pitch.attach(SERVO_PITCH_PIN, 500, 2400);

    servo_roll.write(90 + SERVO_ROLL_OFFSET);
    servo_pitch.write(90 + SERVO_PITCH_OFFSET);

}

void loop() {
    mpu6050.update();

    if (millis() - timer > 10) {

        timer = millis();

        float error_roll = mpu6050.getAngleX();
        float error_pitch = mpu6050.getAngleY();

        float gyro_rate_roll = mpu6050.getGyroX();
        float gyro_rate_pitch = mpu6050.getGyroY();

        if (abs(error_roll) < DEADBAND_ROLL) {
            error_roll = 0;
            gyro_rate_roll = 0;
        } else {
            float delta_roll = -(error_roll * KP_ROLL) - (gyro_rate_roll * KD_ROLL);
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

        int us_roll  = map((servo_roll_pos + SERVO_ROLL_OFFSET) * 100,   0, 18000, 500, 2400);
        int us_pitch = map((servo_pitch_pos + SERVO_PITCH_OFFSET) * 100, 0, 18000, 500, 2400);

        servo_roll.writeMicroseconds(us_roll);
        servo_pitch.writeMicroseconds(us_pitch);

        // Debug
        Serial.printf("E_roll: %3.2f; E_pitch: %3.2f | S_roll: %3d; S_pitch: %3d\n",
            error_roll,
            error_pitch,
            servo_roll.read(),
            servo_pitch.read()
            );
    }
}
